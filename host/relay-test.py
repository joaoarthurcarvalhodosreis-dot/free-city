#!/usr/bin/env python3
"""Relay test: two simulated clients exchange STATE/EVENT via Relay.

The sandbox blocks Python UDP sendto, so the room logic is driven
in-process (same code path main() uses); a subprocess smoke check
verifies the script at least starts and binds. Real UDP forwarding is
also covered from the C++ side in host/lan-menu-test.cpp (wrapped
packets to/from a dummy relay socket).
"""
import importlib.util
import struct
import subprocess
import sys
import time

CODE = 8438
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location(
    "relay", os.path.join(ROOT, "relay", "cidade-livre-relay.py"))
relay_mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(relay_mod)


def wrap(mtype, sender, inner=b"", code=CODE):
    return (b"CLRL" + bytes([2, mtype]) +
            struct.pack(">HIH", code, sender, len(inner)) + inner)


def game_packet(mtype, seq, sender, payload):
    return (b"CLLV" + bytes([4, mtype]) +
            struct.pack(">HII", len(payload), seq, sender) + payload + b"\x00\x00")


def main():
    fails = 0

    def check(ok, what):
        nonlocal fails
        print(f"RELAYTEST {what:<42} {'OK' if ok else 'FAIL'}")
        if not ok:
            fails += 1

    relay = relay_mod.Relay()
    a = ("203.0.113.10", 50001)
    b = ("198.51.100.20", 50002)
    c = ("192.0.2.30", 50003)
    now = 1000.0

    out = relay.handle(wrap(1, 111, b"\x01"), a, now)
    check(len(out) == 1 and out[0][1] == a and out[0][0][5] == 4
          and out[0][0][14] == 1, "hello ack peers=1")
    out = relay.handle(wrap(1, 222), b, now)
    check(len(out) == 1 and out[0][0][14] == 2, "hello ack peers=2")

    state = game_packet(6, 1, 111, bytes(46))
    out = relay.handle(wrap(2, 111, state), a, now)
    check(len(out) == 1 and out[0][1] == b and out[0][0][14:] == state,
          "STATE forwarded A->B unchanged")
    event = game_packet(7, 2, 222, bytes(24))
    out = relay.handle(wrap(2, 222, event), b, now)
    check(len(out) == 1 and out[0][1] == a and out[0][0][14:] == event,
          "EVENT forwarded B->A unchanged")

    out = relay.handle(wrap(1, 333), c, now)
    check(len(out) == 1 and out[0][0][14] == 3,
          "third guest accepted (ate 8)")
    out = relay.handle(wrap(2, 222, event), b, now)
    check(len(out) == 1 and out[0][1] == a,
          "guest DATA only to host")
    out = relay.handle(wrap(2, 111, state), a, now)
    check(sorted(x[1] for x in out) == sorted([b, c]),
          "host DATA to all guests")
    check(relay.handle(b"lixo qualquer", c, now) == [],
          "garbage ignored")
    check(relay.handle(wrap(2, 999, state, code=1111), c, now) == [],
          "other room isolated")
    # endpoint port change (NAT rebinding) follows the newest address
    a2 = ("203.0.113.10", 50099)
    relay.handle(wrap(1, 111), a2, now)
    out = relay.handle(wrap(2, 222, event), b, now)
    check(len(out) == 1 and out[0][1] == a2, "endpoint follows NAT port")
    # BYE frees the slot; timeout expires the rest
    relay.handle(wrap(3, 222), b, now)
    out = relay.handle(wrap(1, 333), c, now)
    check(len(out) == 1 and out[0][0][14] == 2, "bye frees slot")
    relay.expire(now + relay_mod.ROOM_TIMEOUT + 1)
    check(relay.rooms == {}, "rooms expire on timeout")
    # rate limit: flood from one endpoint gets dropped
    relay.handle(wrap(1, 111, b"\x01"), a, now)
    relay.handle(wrap(1, 222), b, now)
    sent = 0
    for _ in range(relay_mod.RATE_LIMIT + 50):
        sent += len(relay.handle(wrap(2, 111, state), a, now))
    check(sent <= relay_mod.RATE_LIMIT, "rate limit drops flood")

    # subprocess smoke: script starts, binds, prints banner
    proc = subprocess.Popen(
        [sys.executable, os.path.join(ROOT, "relay",
         "cidade-livre-relay.py"), "--port", "27971",
         "--bind", "127.0.0.1"],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        time.sleep(0.5)
        check(proc.poll() is None, "relay script starts and binds")
    finally:
        proc.terminate()
        out, _ = proc.communicate(timeout=3)
        print("--- relay banner ---")
        print(out.strip())
    print(f"RELAYTEST {'FAIL' if fails else 'ALL OK'} ({fails} failures)")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
