#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
source "${AMIGA_SDK:-/home/cyberian/Morpheus/tools/amiga-sdk}/env.sh"
mkdir -p build dist/ArcomageHD
gcc -std=c99 -Wall -Wextra -Werror -Isrc src/game.c src/cards.c tests/core_test.c -o build/core_test
./build/core_test
gcc -std=c99 -Wall -Wextra -Werror -Isrc src/game.c src/cards.c tests/effect_dump.c -o build/effect_dump
./build/effect_dump > build/effects.txt
# This installed vbcc miscompiles resource deductions in game_apply at -O1.
# Keep the tiny rules modules at -O0; native cost/effect probes cover the result.
vc +aos68k -cpu=68020 -O0 -Isrc -c src/game.c -o build/game.o
vc +aos68k -cpu=68020 -O0 -Isrc -c src/cards.c -o build/cards.o
vc +aos68k -cpu=68020 -O1 -Isrc src/main.c build/game.o build/cards.o src/audio.c src/visuals.c src/presenter.c src/card_motion.c -lamiga -o dist/ArcomageHD/ArcomageHD
vc +aos68k -cpu=68020 -O1 -Isrc build/game.o build/cards.o tests/core_test.c -o dist/ArcomageHD/CoreTest
vc +aos68k -cpu=68020 -O1 -Isrc build/game.o build/cards.o tests/cost_probe.c -o dist/ArcomageHD/CostProbe
vc +aos68k -cpu=68020 -O1 -Isrc build/game.o build/cards.o tests/effect_dump.c -o dist/ArcomageHD/EffectDump
vc +aos68k -cpu=68020 -O1 tools/display_probe.c -lamiga -o dist/ArcomageHD/DisplayProbe
sha256sum dist/ArcomageHD/ArcomageHD dist/ArcomageHD/CoreTest
