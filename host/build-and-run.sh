#!/bin/sh
# Host check: compile the title against stub xexkit headers and run the
# scripted-input simulation (incl. ammo/crosshair regression checks), the
# blit equivalence test and the LAN 8 protocol/menu tests. Produces
# host-shot-foot.bmp / host-shot-end.bmp and host-save.txt in /tmp.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST -Ihost/stubs \
    src/main.cpp src/lan_net.cpp host/stubs.cpp -o /tmp/cidade-livre-host -lm
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST -Ihost/stubs \
    host/blit-test.cpp src/lan_net.cpp host/stubs.cpp -o /tmp/cidade-livre-blit -lm
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST \
    host/lan-test.cpp src/lan_net.cpp -o /tmp/cidade-livre-lan-test -lm
g++ -std=c++17 -O2 -Wall -Wextra -DHOST_TEST -Ihost/stubs \
    host/lan-menu-test.cpp src/lan_net.cpp host/stubs.cpp \
    -o /tmp/cidade-livre-lan-menu -lm
cd /tmp && rm -f host-save.txt host-config.txt && /tmp/cidade-livre-host
/tmp/cidade-livre-blit
/tmp/cidade-livre-lan-test
/tmp/cidade-livre-lan-menu
python3 "$ROOT/host/relay-test.py"
