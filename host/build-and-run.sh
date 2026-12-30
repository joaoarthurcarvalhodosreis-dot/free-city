#!/bin/sh
# Host check: compile the title against stub xexkit headers and run the
# scripted-input simulation (incl. ammo/crosshair regression checks), the
# blit equivalence test and the LAN 8 protocol/menu tests. Produces
# host-shot-foot.bmp / host-shot-end.bmp and host-save.txt in /tmp.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
# BearSSL/miniz sao C: compila objetos C e linka no host
mkdir -p /tmp/cidade-livre-cobj
for f in src/miniz/miniz_tinfl.c src/bearssl/src/*/*.c; do
    o="/tmp/cidade-livre-cobj/$(echo "$f" | tr / _).o"
    gcc -O2 -DHOST_TEST -Isrc/bearssl/inc -Isrc/bearssl/src -c "$f" -o "$o"
done
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST -Ihost/stubs \
    -Isrc/bearssl/inc -Isrc/bearssl/src \
    src/main.cpp src/lan_net.cpp src/upd_xbox.cpp \
    /tmp/cidade-livre-cobj/*.o \
    host/stubs.cpp -o /tmp/cidade-livre-host -lm -lpthread
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST -Ihost/stubs \
    -Isrc/bearssl/inc -Isrc/bearssl/src \
    host/blit-test.cpp src/lan_net.cpp src/upd_xbox.cpp \
    /tmp/cidade-livre-cobj/*.o host/stubs.cpp \
    -o /tmp/cidade-livre-blit -lm -lpthread
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST \
    host/lan-test.cpp src/lan_net.cpp -o /tmp/cidade-livre-lan-test -lm
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST -Ihost/stubs \
    -Isrc/bearssl/inc -Isrc/bearssl/src \
    host/lan-menu-test.cpp src/lan_net.cpp src/upd_xbox.cpp \
    /tmp/cidade-livre-cobj/*.o host/stubs.cpp \
    -o /tmp/cidade-livre-lan-menu -lm -lpthread
cd /tmp && rm -f host-save.txt host-config.txt && CL_UPD_ZIP="${CL_UPD_ZIP:-$HOME/workspace/your_files/cidade-livre-xbox360/free-city-v1.2.2-xbox.zip}" /tmp/cidade-livre-host
/tmp/cidade-livre-blit
/tmp/cidade-livre-lan-test
/tmp/cidade-livre-lan-menu
python3 "$ROOT/host/relay-test.py"
