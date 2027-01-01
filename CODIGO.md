# Cidade Livre — código-fonte v0.4.4

**Um jogo de 1616Arth, feito com Caju.**

Fonte correspondente à versão Xbox **v0.4.4**: 720p forçado
(saída e render 1280×720), blit direto, LOD curto no 720p e
áudio refeito sem estouro. Protocolo **LAN v7**, sem online.

Hashes da entrega compilada v0.4.4:

- `cidade-livre-v0.4.4-xbox.zip`:
  `2020665e0c189569f87b94a370ad09c34c3cb9223a47e29413a6251b3992d2ba`
- `CidadeLivre/default.xex`:
  `1ab1480ec7cce6f6fab31eaa7a2fc125e6c7f89d9600fa7297f0e31a73eb7bd0`

Teste do Arthur que motivou esta versão: v0.4.2 em 720p com
imagem perfeita a 11 FPS (R57+B24); v0.4.3 subiu para 19 FPS;
a v0.4.4 segue otimizando e corrige o áudio estourado.

## Estrutura

```text
src/main.cpp          jogo Xbox/host: engine, cidade, NPCs, HUD, áudio
src/facades.h         fachadas/decalques texturizados (v1.2.0)
src/facades_data.h    texturas geradas por tools/bake_facades.py
tools/bake_facades.py converte o Downtown City MegaKit em texturas
src/lan_proto.h       protocolo LAN v7, pacotes UDP byte a byte
src/lan_net.h/.cpp    rede Xbox (NetDll) e POSIX para host/Android
host/                 testes e simulação no PC
  build-and-run.sh    compila e roda os testes principais
  stubs/              headers falsos da API xex_* para o host
  shot-city.cpp       capturas da cidade, 1x2 núcleos e fuzz
  blit-test.cpp       equivalência do blit tiled (incl. direto 720p)
  blit-bench720.cpp   benchmark/verificação do blit direto 1280×720
  lan-test.cpp        protocolo e loopback UDP
  lan-menu-test.cpp   menus LAN simulados
xexkit/runtime/       video.c e xex_video.h MODIFICADOS (720p forçado)
android/              camada Android histórica, última usada na v3.17
ps2/                  versão PS2 separada, fonte e Makefile próprios
Makefile              build do XEX via xexkit
xex.toml              título e endereço de carga do XEX
README.md             manual e histórico do jogo
POLIMENTO-1.0.md      roteiro de polimento rumo à 1.0
CODIGO.md             este guia
SHA256SUMS            hashes dos arquivos deste pacote-fonte
```

Não incluídos: restante do xexkit, toolchains, builds, APKs,
XEX/ELF, imagens de teste, checkpoints antigos, saves, configs,
logs e chaves de assinatura.

A camada Android é a última usada no APK v3.17 e fala o protocolo
antigo v6; não entra no LAN v7 sem atualização. A pasta `ps2/` é
outro port, separado do executável Xbox.

## Pontos importantes da v0.4.4

Procure estes nomes em `src/main.cpp`:

| Assunto | Procure por |
|---|---|
| Versão e changelog | `VERSION`, `CHANGELOG[]` |
| Saída 720p/KERNEL/NATIVA | `g_output_sel`, `saida_idx=`, `saida_v042=` |
| Superfície forçada | `xex_video_force_width` (jogo e `xexkit/runtime/video.c`) |
| Blit direto 1:1 | `blit direto 1:1` em `blit_to_window` |
| LOD do 720p | `720p mantido, LOD mais curto` em `apply_detail` |
| Áudio limpo | `audio_fill`, `sfx`, `sine_lut` |
| Resoluções internas | `TIER_W`, `TIER_H`, `RES_OPT_TIER` |
| Letras proporcionais | `text_res_scale` |
| Contador FPS/R+B | textos `720P1280X720`, `KERNEL`, `NATIVA` |
| Protocolo LAN | `LAN_PROTO_VERSION` em `src/lan_proto.h` |
| Save/config | `cidade-livre-save.txt`, `cidade-livre-config.txt` |
| Armas | `WEAPONS[W_COUNT]` |
| Veículos | `VEHICLES` |
| Cidade | `GRID`, `PITCH` |
| NPCs/trânsito | `director_caps` |

Segurar **Back ao abrir** volta a saída para KERNEL (anti tela
preta). Em Start → OPCOES → SAIDA TV dá para alternar
KERNEL/NATIVA/720P, valendo ao reabrir.

Se mudar o formato dos pacotes LAN, suba `LAN_PROTO_VERSION` e
atualize os testes em `host/lan-test.cpp`. Todos os aparelhos da
sessão precisam usar o mesmo protocolo.

## Testes no PC

Requer `g++` em Linux ou WSL:

```sh
bash host/build-and-run.sh
```

Compila contra os stubs do host e roda simulação, blit, protocolo
LAN e menus LAN. Temporários vão para `/tmp`.

## Compilar o XEX

Build com xexkit + toolchain libxenon. Base do xexkit usada:

```text
4d31cedd2fd75c5376ad1ce427a8a36376509041
https://git.kristoffersson.info/repos/xexkit.git
```

Clone o xexkit ao lado do `Makefile` e **substitua**
`xexkit/runtime/video.c` e `xexkit/runtime/xex_video.h` pelos
arquivos modificados deste pacote (são eles que permitem a
superfície forçada 1280×720; sem isso o 720p não funciona):

```sh
git clone https://git.kristoffersson.info/repos/xexkit.git
cp xexkit-runtime-modificado/video.c xexkit/runtime/video.c
cp xexkit-runtime-modificado/xex_video.h xexkit/runtime/xex_video.h
```

Com Docker e a imagem `free60/libxenon`:

```sh
docker run --rm -v "$PWD":/src -w /src \
  -e DEVKITXENON=/usr/local/xenon free60/libxenon make -j4
```

Resultado: `build/cidade-livre/default.xex`. Ao instalar,
substitua só o `default.xex` e mantenha save e config.

## Créditos

**Cidade Livre — um jogo de 1616Arth, feito com Caju.**
