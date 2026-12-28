#!/usr/bin/env python3
"""Cidade Livre relay (tunel) v0.6.0 -- junta ate 8 jogadores sem abrir porta.

Uso:
    python3 cidade-livre-relay.py              # UDP 27961 em 0.0.0.0
    python3 cidade-livre-relay.py --port 27961 --bind 0.0.0.0

Rode num PC ligado com IP publico (ou no PC de um amigo com a porta
UDP aberta no roteador dele). Nao existe servidor publico nosso: o
relay roda no PC de voces. O host escolhe CRIAR VIA RELAY, os amigos
ENTRAR VIA RELAY, todos digitam o IP deste relay + o MESMO codigo.
Ninguem abre porta em casa: todos conectam "para fora".

Protocolo (wrapper CLRL, ver src/lan_proto.h):
    0..3 magic "CLRL"  4 versao  5 tipo  6..7 codigo da sala (BE)
    8..11 sender id (BE)  12..13 tamanho interno (BE)  14.. pacote
Tipos: 1 HELLO (registra/renova, payload 1 byte: 1=host 0=convidado),
2 DATA (pacote do jogo), 3 BYE, 4 ACK (payload = jogadores na sala).
DATA do host vai p/ todos os convidados; de convidado, so p/ o host
(o host retransmite, como no LAN). Versao do wrapper: 2.

Seguranca: o codigo de 4 digitos e so uma trava simples, nao senha.
Quem souber IP+porta+codigo pode entrar na sala (max. 8 por sala).
Nao rode relay publico aberto sem pensar: qualquer um pode usar.
Limites: salas, taxa por endpoint e tamanho de pacote sao limitados;
salas vazias expiram. Somente biblioteca padrao do Python 3.
"""

import argparse
import socket
import struct
import sys
import time

MAGIC = b"CLRL"
VERSION = 2
HEADER = 14
MAX_PACKET = HEADER + 256          # pacote do jogo tem no max. 256 B
HELLO, DATA, BYE, ACK = 1, 2, 3, 4
ROOM_TIMEOUT = 30.0                # s sem HELLO/DATA = endpoint fora
MAX_ROOMS = 64
RATE_LIMIT = 600                   # pacotes/s por endpoint (jogo usa ~70 com snapshots v3.14)
RATE_WINDOW = 1.0


class Endpoint:
    __slots__ = ("addr", "sender", "last_seen", "rate_count",
                 "rate_start", "is_host")

    def __init__(self, addr, sender, now):
        self.addr = addr
        self.sender = sender
        self.is_host = False
        self.last_seen = now
        self.rate_count = 0
        self.rate_start = now


def parse_packet(data):
    """Retorna (tipo, codigo, sender, interno) ou None se invalido."""
    if len(data) < HEADER or len(data) > MAX_PACKET:
        return None
    if data[0:4] != MAGIC or data[4] != VERSION:
        return None
    mtype = data[5]
    if mtype not in (HELLO, DATA, BYE, ACK):
        return None
    code, sender, inner_len = struct.unpack(">HIH", data[6:14])
    if HEADER + inner_len != len(data):
        return None
    return mtype, code, sender, data[HEADER:]


def build_ack(code, peers):
    return MAGIC + bytes([VERSION, ACK]) + struct.pack(">HIH", code, 0, 1) + bytes([peers])


class Relay:
    """Logica das salas, separada do socket p/ poder testar sem rede.

    handle(data, addr, now) -> lista de (data, addr) p/ enviar.
    """

    def __init__(self, log=lambda msg: None):
        self.rooms = {}  # codigo -> {sender_id: Endpoint}
        self.log = log

    def expire(self, now):
        for code in list(self.rooms):
            room = self.rooms[code]
            for sender in list(room):
                if now - room[sender].last_seen > ROOM_TIMEOUT:
                    self.log(f"sala {code}: {room[sender].addr} saiu (timeout)")
                    del room[sender]
            if not room:
                del self.rooms[code]

    def handle(self, data, addr, now):
        self.expire(now)
        parsed = parse_packet(data)
        if parsed is None:
            return []  # lixo/varredura: ignora em silencio
        mtype, code, sender, inner = parsed
        if sender == 0 or mtype == ACK:
            return []
        room = self.rooms.get(code)
        if room is None:
            if len(self.rooms) >= MAX_ROOMS:
                return []
            room = self.rooms[code] = {}
        ep = room.get(sender)
        if ep is None:
            if len(room) >= 8:
                return []  # sala cheia (8 jogadores)
            ep = room[sender] = Endpoint(addr, sender, now)
            self.log(f"sala {code}: entrou {addr} ({len(room)}/8)")
        if ep.addr != addr:  # porta do NAT mudou: segue a mais recente
            self.log(f"sala {code}: {ep.addr} -> {addr}")
            ep.addr = addr
        if mtype == BYE:  # v0.9.0 BYE nunca cai no rate-limit
            self.log(f"sala {code}: {addr} saiu (BYE)")
            del room[sender]
            if not room:
                del self.rooms[code]
            return []
        if now - ep.rate_start >= RATE_WINDOW:
            ep.rate_start = now
            ep.rate_count = 0
        ep.rate_count += 1
        if ep.rate_count > RATE_LIMIT:
            return []  # flood nao renova last_seen: expira
        ep.last_seen = now
        if mtype == HELLO:
            if inner and inner[0] == 1:
                # v0.9.0 segundo host no mesmo codigo: recusa
                # (sem ACK a tela avisa relay nao respondeu;
                # troque o codigo) em vez de fundir as salas.
                if any(o.is_host for sid, o in room.items()
                       if sid != sender):
                    self.log(f"sala {code}: 2o host recusado "
                             f"{addr} (troque o codigo)")
                    return []
                ep.is_host = True
            elif inner:
                ep.is_host = False
            return [(build_ack(code, len(room)), addr)]
        # DATA: host -> todos os convidados; convidado -> so o host
        if ep.is_host:
            return [(data, other.addr)
                    for other_sender, other in room.items()
                    if other_sender != sender]
        return [(data, other.addr)
                for other in room.values() if other.is_host]


def main():
    ap = argparse.ArgumentParser(description="Cidade Livre relay UDP")
    ap.add_argument("--port", type=int, default=27961,
                    help="porta UDP (padrao 27961)")
    ap.add_argument("--bind", default="0.0.0.0",
                    help="endereco de escuta (padrao 0.0.0.0)")
    args = ap.parse_args()
    if not (1 <= args.port <= 65535):
        ap.error("--port fora de 1..65535")

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.bind((args.bind, args.port))
    except OSError as e:
        print(f"[relay] nao consegui abrir UDP {args.port}: {e}")
        print("[relay] outro relay ja esta rodando nessa porta?")
        return 1
    sock.settimeout(1.0)
    print(f"[relay] escutando UDP {args.bind}:{args.port} "
          f"(Ctrl+C para parar)", flush=True)
    print("[relay] jogadores: ONLINE SEM PORTAS > CRIAR/ENTRAR VIA "
          "RELAY, IP deste PC + mesmo codigo", flush=True)

    def log(msg):
        print(f"[{time.strftime('%H:%M:%S')}] {msg}", flush=True)

    relay = Relay(log)
    try:
        while True:
            try:
                data, addr = sock.recvfrom(2048)
            except socket.timeout:
                relay.expire(time.time())
                continue
            for out_data, out_addr in relay.handle(data, addr, time.time()):
                sock.sendto(out_data, out_addr)
    except KeyboardInterrupt:
        print("\n[relay] parando.", flush=True)
    finally:
        sock.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
