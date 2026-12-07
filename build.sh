#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
source "${AMIGA_SDK:-/home/cyberian/Morpheus/tools/amiga-sdk}/env.sh"
mkdir -p build dist/ArcomageHD
gcc -std=c99 -Wall -Wextra -Werror -Isrc src/game.c src/cards.c tests/core_test.c -o build/core_test
./build/core_test
gcc -std=c99 -Wall -Wextra -Werror -Isrc src/game.c src/cards.c tests/effect_dump.c -o build/effect_dump
./build/effect_dump > build/effects.txt
vc +aos68k -cpu=68020 -O1 -Isrc src/main.c src/game.c src/cards.c src/audio.c src/visuals.c src/presenter.c -lamiga -o dist/ArcomageHD/ArcomageHD
vc +aos68k -cpu=68020 -O1 -Isrc src/game.c src/cards.c tests/core_test.c -o dist/ArcomageHD/CoreTest
vc +aos68k -cpu=68020 -O1 tools/display_probe.c -lamiga -o dist/ArcomageHD/DisplayProbe
sha256sum dist/ArcomageHD/ArcomageHD dist/ArcomageHD/CoreTest
