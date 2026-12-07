# Native port status — 7 December 2026

## Authorized target

Workbench application in C/asm with a private screen, 8SVX audio and an
architecture allowing later network play. The owner changed moving cards from
sprite pairs to BOBs, requested more colours and lower cards with complete text.
Work remains
in `D:\Projekty_ruzne\Amiga-ArcomageHD`; the existing shared SDK is used read-only.
All bulk Amiga communication uses a combined 180,000 B/s paced relay.

## Implemented

- Native 68020 C executable, OS-managed 640×512 DBLPAL non-interlaced screen,
  256 colours. The owner selected the same video mode as Workbench after initially
  choosing a 512-line layout. `--pal` retains PAL interlace as an explicit option.
- All 102 source card effects, weighted draws, production, special cards and
  victory conditions. Deterministic RNG is an intentional platform adaptation.
- Simple CPU opponent, local hotseat, mouse/keyboard input, save/load.
- BOB cards, two OS `ScreenBuffer` images, safe/display notifications and a
  bounded clean path cache. The displayed bitmap is never directly repainted.
- 102 complete 96×170 card faces, with full names, illustrations, complete effect
  descriptions and costs. Conversion asserts every description fits without
  truncation; `build/card-text-coverage.json` records all 102 results.
- Original scenery, separate red/blue roof images, stone tower bodies and masked
  walls. Updated tower heights, raised selected card and BOB card movement.
- Large card/background atlases live in Fast RAM; a small Chip RAM bitmap stages
  card blits. The scene and hand can redraw separately.
- All 15 MP3 effects converted locally to 22,050 Hz mono signed PCM in 8SVX.
  Masters stay in Fast RAM; separate intro/effects channels use bounded Chip
  DMA buffers. The intro uses two queued writes <=131,070 bytes each.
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
- Read-only native `DisplayProbe` measured the current Workbench as 712×562,
  DisplayID `0x000A9004`, `DBLPAL:High Res No Flicker`, `interlaced=0`, pixel
  period 35 ns, max depth 8, attached sprites supported. The nominal mode is
  640×512; the current monitor driver allows overscan to 720×564. This establishes
  that the connected video chain already displays DBLPAL, without inferring
  compatibility just from the RGB connector.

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
  requested reboot approval; no reboot was issued by this chat. A later live
  check found only Workbench and 1,705 KB free Chip RAM again, so the stale
  resources were no longer present and testing could resume.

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

## BOB / 256-colour revision

The earlier DBLPAL sprite build completed eight moves and exited cleanly;
`build/dblpal-smoke.log` records mode `000a9004`, `interlaced=0` and normal cleanup.
The subsequent owner-requested change replaces those sprites with BOBs.

Native timing recipe: same initial seed 1, same first card 43 (Ruby), 640×512
DBLPAL, 256 colours, 21 BOB frames. No screenshots or transfers during motion.
DateStamp timing is 50 ticks/s. All variants keep the full card text.

| Variant | Motion interval | Maximum frame interval | Scene composition total |
|---|---:|---:|---:|
| Initial BOB implementation | 171 ticks / 3.42 s | 38 ticks / 760 ms | 305 ticks / 6.10 s, 8 calls |
| Chip background + smaller BOB cache | 94 ticks / 1.88 s | 17 ticks / 340 ms | 385 ticks / 7.70 s, 7 calls |
| Fast background + path restoration + fewer redraws | 80 ticks / 1.60 s | 5 ticks / 100 ms | 70 ticks / 1.40 s, 2 calls |

Evidence is in `build/bob-motion-baseline.log`, `build/bob-motion-cached.log` and
`build/bob-motion-final.log`. Changes include rendering overlap, bounded path
restoration, retaining the faster CPU background copy, repainting two cards on
hover and removing expensive tower interpolation. This is a whole-action
comparison, not proof that one isolated cache change caused every improvement.
The final bounded run averages about 12.5 motion intervals/s; it is not a claim
of 50 fps or that all perceptible stepping is eliminated.

The initial 256-colour smoke timed out after seven moves at 60 seconds and exited
cleanly, restoring 1,705 KB free Chip RAM (`build/bob-smoke.log`). It is not a PASS.
The final smoke completes eight full 21-frame BOB moves and exits cleanly:
`build/bob-smoke-final.log`. Motion intervals range from 78 to 81 ticks; all
maximum frame intervals are 5 ticks. During play 573,360 bytes Chip RAM remain
free; after closing, 1,705 KB are free again.

The first separate-channel intro test still ended after 179 ticks. The source
sample is 209,456 bytes, exceeding Paula's 65,535-word DMA limit; the single
oversized write truncated to about 3.6 seconds without a device error. After
splitting the write into 131,070 + 78,386 bytes, the intro-overlap test passed:
two channels, effect after 50 ticks, total 474 ticks / 9.48 seconds and no device
errors (`build/intro-chunked-test.log`). This confirms device-level duration,
not an independent analog capture of the join between buffers.

Final native UI checks exercised multiple hover selections, save, a real move,
load and another hover. `build/native-bob-256.png` shows the restored turn-0 game
and contains 256 distinct RGB colours. A targeted normal Ctrl-C stopped our
live process within 0.2 seconds; `build/bob-ui-and-ctrlc.log` ends in `EXIT clean`
and the following live check again found 1,705 KB free Chip RAM. Representative
text logs are copied to `docs/validation/` for repository readers.

Final BOB binary SHA256:
`d1c702b92952dc2c2fc680538536b686c2f8ed59f0206955d892712814759479`.
