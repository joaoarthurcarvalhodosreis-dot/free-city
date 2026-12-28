# Cidade Livre — relay (túnel)

O relay junta até 8 jogadores de redes diferentes **sem abrir porta no
roteador de casa** (efeito VPN): os dois conectam "para fora" num
PC/VPS, e ele repassa os pacotes do jogo entre os dois.

## Como rodar

Pré-requisito: um **PC ligado durante o jogo** — Windows
(`CidadeLivre-Relay.exe`, sem instalar nada) ou Python 3
(`cidade-livre-relay.py`, só biblioteca padrão) — com **IP público**
ou com a porta UDP aberta no roteador dele. **Não existe servidor
público nosso**: o relay roda no PC de vocês.

```sh
python3 cidade-livre-relay.py            # UDP 27961
python3 cidade-livre-relay.py --port 27961 --bind 0.0.0.0
```

Se o relay estiver atrás de roteador, abra **UDP 27961** para o PC que
roda o relay (redirecionamento de porta) e libere no firewall.

## Como jogar

1. Host: menu inicial → **ONLINE SEM ABRIR PORTAS** → **CRIAR VIA
   RELAY**, digita o **IP do relay** (porta `00000` = 27961) e um
   **código** de sala.
2. Amigos (até 7): **ENTRAR VIA RELAY**, mesmo IP do relay +
   **mesmo código**. Todos em versões compatíveis (Xbox v0.9.0 / APK 0.6.1).
3. A tela mostra `RELAY RESPONDEU: SIM` e quantos estão na sala.
   Conectando, o HUD mostra `RELAY <ping>MS`.

## Segurança e limites

- O código de 4 dígitos é uma trava simples, **não é senha**: quem
  souber IP + porta + código pode entrar (máx. 8 por sala).
- Não deixe um relay público aberto sem pensar: qualquer pessoa pode
  usá-lo para jogar (o tráfego é só do jogo, com limite de taxa).
- Salas expiram após 30 s sem sinal. O relay não guarda nada em disco
  e só repassa pacotes do formato do jogo (máx. ~270 bytes).
- O ping passa pelo relay: quanto mais perto (mesma região), melhor.
