# Free City

**Um jogo de 1616Arth, feito com Caju.** 🍊

Jogo homebrew de cidade aberta para **Xbox 360 desbloqueado (RGH/JTAG)**,
escrito em C++ nativo a partir do jogo HTML original do Arthur. Antes se
chamava **Cidade Livre**; o nome novo é **Free City**.

Estado atual: **v0.9.0 candidata** a versão final de usuário, com a
v0.9.1 (balanceamento de combate e o nome novo no jogo) a caminho.
O código neste repositório é o snapshot estável da v0.9.0.

## O jogo

- Cidade aberta com 6 bairros, facções, reputação e território
- Campanha de 30 objetivos + contratos pós-campanha
- 8 trabalhos, corrida em 3 circuitos, eventos de rua
- Banco, lojas, oficina, garagem, casa, hospital e delegacia
- Telhados, tirolesas, metrô, esgoto, barco para as ilhas e helicóptero
- Carros, motos, ônibus, caminhões, jeep armado e blindado, com drift
- Arsenal completo, cobertura, aliados e celular no jogo
- Clima com chuva e resolução dinâmica, dia e noite
- **Multiplayer até 8 jogadores**: LAN no mesmo Wi-Fi, online sem abrir
  portas, online direto por IP+código e relay por PC. Xbox e celular
  jogam juntos no mesmo protocolo.

## Instalar no Xbox

1. Copie a pasta do jogo (`CidadeLivre`, com o `default.xex` dentro)
   para o HD ou pen drive do Xbox, por FTP ou gerenciador de arquivos.
2. Abra o `default.xex` pelo Aurora, Freestyle ou DashLaunch.
3. O progresso e as opções ficam salvos ao lado do jogo; atualizar é só
   trocar o `default.xex` mantendo a pasta.

Guia completo do jogador: [docs/README-JOGADOR.md](docs/README-JOGADOR.md).

## Online e LAN

Na tela inicial:

- **LAN (mesmo Wi-Fi):** um cria a sala, os outros entram, sem digitar nada.
- **Online sem abrir portas:** o host cria e mostra IP:porta e código;
  o convidado entra com eles e o host confirma o IP do convidado.
- **Online normal:** direto por IP+código, com tentativa de abrir a
  porta UDP 27960 via UPnP/NAT-PMP/PCP.
- **Relay:** um PC ligado roda o relay da pasta [relay/](relay/) e todos
  entram por ele com o mesmo código. Não há servidor público do jogo;
  o PC do relay precisa ficar ligado e acessível.

## Compilar

Requer a toolchain libxenon e o [xexkit](https://git.kristoffersson.info/repos/xexkit.git)
(base `4d31cedd2fd75c5376ad1ce427a8a36376509041`). Clone o xexkit ao lado
do `Makefile` e substitua o runtime pelos arquivos modificados de
`xexkit-runtime-modificado/` — são eles que permitem a superfície na
resolução escolhida e a cópia para a TV em outro núcleo:

```sh
git clone https://git.kristoffersson.info/repos/xexkit.git
cp xexkit-runtime-modificado/video.c xexkit/runtime/video.c
cp xexkit-runtime-modificado/xex_video.h xexkit/runtime/xex_video.h
docker run --rm -v "$PWD":/src -w /src \
  -e DEVKITXENON=/usr/local/xenon free60/libxenon make -j4
```

Resultado: `build/cidade-livre/default.xex`.

Testes no PC (Linux/WSL, requer `g++`):

```sh
bash host/build-and-run.sh
```

## Estrutura

```text
src/main.cpp        jogo: engine, cidade, NPCs, HUD, áudio, menus
src/lan_proto.h     protocolo multiplayer v7 (UDP)
src/lan_net.*       rede Xbox e POSIX
src/online.h        online sem portas, relay e diagnóstico
host/               testes e simulação no PC
relay/              relay em Python para jogar via PC
docs/               guia do jogador, histórico e roteiros
VERSIONS.md         todas as versões já empacotadas, com SHA-256
```

## Versões

Todas as versões empacotadas durante o desenvolvimento estão listadas em
[VERSIONS.md](VERSIONS.md), com data, tamanho e SHA-256. Os binários não
estão neste repositório ainda; a lista serve para anexar cada pacote como
release.

## Créditos

**Free City — um jogo de 1616Arth, feito com Caju.**
