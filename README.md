# Arcomage HD — Amiga port

Native C implementation for Amiga 1200 / AGA, AmigaOS 3.1 or later,
68020+, 2 MB Chip RAM and Fast RAM. Project and Amiga port: **Cyberian**.
Based on [ArcoMage HD](https://github.com/arcomage/arcomage-hd) by Tom Chen.

This is the first playable native version, not a feature-complete recreation of
the web application's presentation and options. The game rules include all
102 cards, their weighted draws, extra turns, forced discards, resource production,
tower/resource victories and draws. Play against a simple one-ply CPU opponent
or in local hotseat mode.

The application runs alongside Workbench on its own **DBLPAL 640×512
non-interlaced, 256-colour screen**. The connected Amiga's Workbench was measured
using this same mode (`0x000A9004`) with a larger overscan area. It requires a
monitor/video chain that accepts DBLPAL; an RGB connector alone does not establish
compatibility. `--pal` explicitly selects the older PAL interlaced mode.
Graphics use OS bitmap/blitter operations. Moving cards are **BOBs**, restored
from a cache of their path. Two `ScreenBuffer` images alternate; drawing waits
for the safe notification and switching respects the display notification.
No card uses hardware sprites. The OS retains control; other screens and tasks
remain available. Audio uses `audio.device` and mono signed 8-bit 8SVX samples.

Each of the 102 card faces contains its full name, illustration, full effect and
resource cost. The layout uses the original background, red/blue tower roofs,
stone tower bodies and textured walls. Tower height follows its game value.
Cards are 96×170 pixels, reduced from 96×190 while keeping all descriptions and
the same font size. They use the upstream Roboto Condensed font rendered during
conversion, requiring no font installation on Amiga. Hover lifts a card. Tower
height updates directly; repeated interpolation was removed to reduce delays.

Intro music and effects have separate Paula channels. PCM masters are kept in
Fast RAM and copied into bounded Chip RAM playback buffers. Writes longer than
131,070 bytes are split into queued requests so the introduction is not truncated
by Paula's 16-bit word-length register. On a single available channel, the intro
is preserved and short effects are skipped until it finishes.

## Run

Copy the `dist/ArcomageHD` drawer to your Amiga hard disk. From a Shell:

```text
Work:ArcomageHD/ArcomageHD --icon Work:ArcomageHD/ArcomageHD
Work:ArcomageHD/ArcomageHD
```

The first command creates a standard Workbench Tool icon; subsequently start
the application by double-clicking its icon. `Data/` must be beside the executable.

| Input | Action |
|---|---|
| Hover a card | Raise and select it; all descriptions remain on the cards |
| Left click / 1–6 / Return | Play card / play selected card |
| Right click / D then select | Discard |
| Shift + 1–6 | Discard that card |
| H | Toggle CPU / local hotseat |
| N | New game |
| S / L | Save / load `PROGDIR:Arcomage.sav` |
| Esc / Q | Exit and return to Workbench |

`--smoke` plays eight BOB moves and exits; failing to complete them is an error.
`--demo` enables autoplay. `CoreTest` runs the portable core tests on Amiga.
`--audio-test` checks that all 15 samples load and that three device writes finish.
`--dblpal` explicitly selects the default non-interlaced mode; it can be combined
with `--smoke` or `--demo`. Unavailable display modes fail without opening a screen.
`DisplayProbe` reports the current Workbench mode and DBLPAL properties without
changing the display or preferences.
`--motion-test` profiles the same seeded first move; timing logs use 50 ticks/s.
`--intro-test` starts an effect one second into the introduction and checks that
both channels complete while preserving the full intro duration.

## Build

The upstream reference is pinned to commit
`efa3ea4120ce2aef4625c50d492a733cf3afbbf7` (version 2.0.3).
Keep it in an ignored `upstream/` directory:

```sh
git clone https://github.com/arcomage/arcomage-hd.git upstream
git -C upstream checkout efa3ea4120ce2aef4625c50d492a733cf3afbbf7
python -m pip install -r requirements-tools.txt
python tools/generate_cards.py
python tools/prepare_assets.py
bash build.sh
node tests/compare_effects.mjs
```

The build uses an existing vbcc/vasm/vlink SDK. Set `AMIGA_SDK` to its root
containing `env.sh`, or adapt the build to your SDK. The local default is
`/home/cyberian/Morpheus/tools/amiga-sdk`. No global installation is changed.
On the original Windows machine FFmpeg is installed locally in `.tools/`;
the asset converter also accepts a normal `imageio_ffmpeg` installation.
Build in WSL using the Windows project's `/mnt/d/...` path.

Original media are **not included in this repository**. The conversion script
reads your separately obtained upstream checkout. See [THIRD_PARTY.md](THIRD_PARTY.md)
before distributing media or an assembled game package. Conversion to 8SVX does
not change the source material's rights.

## Validation and limitations

The C effect implementation is checked against the actual upstream TypeScript
for 6,528 state/card combinations. The core suite also completes 100 seeded AI
games, rejects stale commands and roundtrips the portable save representation.
Native evidence, including initial failures and corrections, is described in
[docs/STATUS.md](docs/STATUS.md).

Scene and cards share a 256-entry palette with no sprite reservation. Background
and card atlases stay in Fast RAM. Chip RAM contains two screen buffers, a bounded
BOB path cache, blitter staging images and two audio playback buffers.
There is no localization, tavern/settings UI or web game's AI port yet. Fonts are
the system font for live counters and the original condensed font on cards.
This version uses C; assembly optimization should follow a
measured bottleneck. The blitter performs the graphics acceleration.

Network play is planned, not implemented. The portable core already accepts
validated `Command` values with a sequence, player, hand slot, expected card and
play/discard operation. It has a fixed endian-independent state representation
and checksum. A future host-authoritative `bsdsocket.library` adapter can use this
interface without changing rendering or rules. Browser WebRTC compatibility is
not provided.

## Communication with the Amiga

Use `python tools/amiga.py <wasabi arguments>` for all project transfers and
screenshots. It routes Wasabi through a localhost TCP relay pacing the combined
traffic in both directions at **180,000 bytes/s**, in 1 KB blocks. This leaves
headroom under the requested 200 kB/s ceiling. Do not run competing transfer
wrappers simultaneously. This does not impose a machine-wide limit on unrelated
applications.

`python tools/amiga.py --deploy` uploads the prepared distribution to
the new `Work:ArcomageHD` drawer; `--update` uploads to an existing drawer and
`--visuals` updates just the executable and visual assets.
Set `WASABI_EXE` and `AMIGA_HOST` for another installation.
The key comes from `WASABI_KEY`, with Windows user-environment fallback. Keys are
never written into this repository.

## Attribution

- **Cyberian** — Amiga port, project design and direction.
- **Tom Chen** — original ArcoMage HD code and reference implementation (MIT).
- **New World Computing / The 3DO Company** — original Arcomage and original media.
- Implementation assistance: OpenAI Codex.

See [LICENSE](LICENSE), [THIRD_PARTY.md](THIRD_PARTY.md) and the original
[upstream credits](https://github.com/arcomage/arcomage-hd/blob/main/CREDIT.md).
