# Cidade Livre -- Xbox 360 RGH title (xexkit)
# Build inside an environment with the xenon GCC toolchain + xex-link:
#   DEVKITXENON=/path/to/devkitxenon make
# Output: build/cidade-livre/default.xex
XEXKIT     := xexkit
TITLE      := cidade-livre
TITLE_SRC  := src/main.cpp src/lan_net.cpp
TITLE_TOML := xex.toml
# v3.8: fp-contract=fast lets Xenon emit fmadd in the rasterizer/
# transforms; trapping-math off is safe (no FP traps used)
TITLE_FLAGS := -O3 -fno-math-errno -ffp-contract=fast -fno-trapping-math -mcpu=cell -mtune=cell -funroll-loops

all: title
include $(XEXKIT)/mk/xexkit.mk
