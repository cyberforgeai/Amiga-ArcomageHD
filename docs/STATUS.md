# Native port status — 7 December 2026

## Authorized target

Workbench application in C/asm with a private screen, moving cards using sprite
pairs, 8SVX audio and an architecture allowing later network play. Work remains
in `D:\Projekty_ruzne\Amiga-ArcomageHD`; the existing shared SDK is used read-only.
All bulk Amiga communication uses a combined 180,000 B/s paced relay.

## Implemented

- Native 68020 C executable, OS-managed 640×512 PAL interlaced screen, 64 colours;
  the owner explicitly chose this higher-resolution mode for readable cards.
- All 102 source card effects, weighted draws, production, special cards and
  victory conditions. Deterministic RNG is an intentional platform adaptation.
- Simple CPU opponent, local hotseat, mouse/keyboard input, save/load.
- Two attached 64-pixel AGA sprites (2 and 3) for each animated card.
- 102 complete 96×190 card faces, with full names, illustrations, complete effect
  descriptions and costs. Conversion asserts every description fits without
  truncation; `build/card-text-coverage.json` records all 102 results.
- Original scenery, separate red/blue roof images, stone tower bodies and masked
  walls. Dynamic tower heights, raised selected card and sprite card movement.
- Large card/background atlases live in Fast RAM; a small Chip RAM bitmap stages
  card blits. The scene and hand can redraw separately.
- All 15 MP3 effects converted locally to 22,050 Hz mono signed PCM in 8SVX.
  `audio.device` owns allocation and playback; no direct Paula takeover.
- Standard Tool icon generator and clean return to Workbench.
- Portable state and command interfaces for a later socket transport.

## Verified evidence

- Host GCC test: 100 seeded AI games complete; valid state roundtrips, stale
  commands rejected, Prism/Lodestone special cases and simultaneous defeat tested.
- Node comparison against original TypeScript: all 6,528 effect vectors match.
- The same core test executable passes on the connected Amiga.
- Native screen opens and `audio.device` opens.
- All 15 converted 8SVX files load on Amiga. Three representative `audio.device`
  writes (`deal`, `tower_up`, `damage`) complete without device errors:
  local `build/audio-test.log`. This establishes device-level playback, not an
  independently recorded analog output measurement.
- Eight native animated moves allocate sprites 2 and 3 and exit cleanly:
  local `build/final-smoke.log` (final build); `build/sprite-separate.log`
  preserves the first successful correction.
- Native screen and artwork visually inspected after Chip RAM correction:
  local `build/native-corrected.png`.
- Save/load exercised through actual keyboard input and a 112-byte save downloaded.
- Actual Workbench drawer/icon double-click successfully launches the application;
  `build/workbench-settled.png` and `build/workbench-redrawn.png` show the stable
  screen and a subsequent keyboard-triggered redraw.

## Preserved failures and corrections

- Initial native smoke test moved the game forward but sprite allocation failed.
  `build/amiga-smoke.log` contains an incorrectly optimistic initial PASS label;
  that label is not evidence that sprites worked. Subsequent smoke checks were
  corrected to fail if any sprite allocation fails.
- `GSTAG_ATTACHED` allocation failed even with free sprite channels. Diagnostic:
  `build/sprite-diagnostic.log`. Separate `GetExtSpriteA` calls for 2 and 3 work.
- Initial illustration capture showed random pixels because source planes were
  in Fast RAM. Source art is now in Chip RAM for blitter DMA. The initial capture
  is retained as `build/native-demo.png`; the corrected one is separate.
- `C:WBRun` is absent on this Amiga. Actual Workbench icon launch is tested through
  the Workbench UI instead of relying on that command.
- Final comparison with upstream dev settings corrected Lodestone's discard
  protection to apply during forced discard too (`canDiscardUndiscardableWhenDDP`
  is false). A targeted regression assertion covers this case.
- The first 640×512 native check revealed that a four-plane card blit leaves
  upper destination planes untouched on the six-plane scene. Cards now clear
  all destination planes before blitting. The faulty and corrected captures
  are preserved separately as `build/native-rich-ui.png` and
  `build/native-rich-ui-corrected.png`.
- The first new UI smoke test's 35-second external limit was too short. It was
  interrupted after seven completed moves, leaving native resources allocated
  because the runtime aborted before cleanup. `build/rich-ui-smoke.log` is a
  failed/incomplete test, not a PASS. The subsequent change overrides vbcc's
  `_chkabort` hook to request a normal loop exit and adds explicit break checks
  during animation. It also redraws only the scene during four tower animation
  steps and only the hand on hover. Hardware cleanup requires the separately
  requested reboot approval; it is not silently performed.

## Remaining boundaries

Network transport, localization, full settings/tavern UI, stronger AI and visual
polish remain future work. The native sound device opening is not a calibrated
analog audio measurement. Original assets' redistribution rights are separate
from the MIT code; no media are committed to the source repository.

## Earlier verified baseline hashes

```text
d66b9329db8f3443a99943b4199312d03c07ae93e028e77f08d99beebc9ba07a  ArcomageHD
0a402e7d9e7a47942252e8f29fdae305ed0f360a1330261c255711832013bef0  CoreTest
```

The core executable passed on Amiga after the forced-discard rule correction.
These hashes identify the earlier 640×256 baseline, not the subsequent 640×512
UI build. Its rules and original-effect comparison passed without mismatches.
