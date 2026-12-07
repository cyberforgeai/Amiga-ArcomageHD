# Provenance and third-party material

This port follows ArcoMage HD 2.0.3, source commit
`efa3ea4120ce2aef4625c50d492a733cf3afbbf7`:
https://github.com/arcomage/arcomage-hd

`src/cards.c` is a generated C translation of `src/data/cards.ts`.
`src/game.c` follows the reference effect helpers, default settings, draw and turn
rules.
The original code's copyright holder is Tom Chen (tomchen.org); its complete MIT
notice is preserved in LICENSE. The Amiga-specific implementation and tools are
also provided under MIT, with the original notice retained for derived portions.

The upstream CREDIT.md distinguishes the MIT code from original Arcomage media,
text and appearance, which it identifies as copyrighted by The 3DO Company and
related rights holders. Its reliance on fair use is the upstream project's
position; this port does not assert a general redistribution permission for
those materials. Converted copies retain their original rights status.

The repository does not ship card artwork, sound files, an upstream checkout or
assembled game packages. The local asset converter can build them from a
separately obtained reference checkout. Local outputs are ignored by Git.

The card-face converter renders the upstream Roboto Condensed Bold font into
card images. The upstream credits identify Christian Robertson et al. as its
authors and the Apache License 2.0 as its license. Font binaries are not included
in the native executable or source repository. Scene, tower and wall conversions
use the same separately obtained original media as the card illustrations.

Original source credits:
https://github.com/arcomage/arcomage-hd/blob/efa3ea4120ce2aef4625c50d492a733cf3afbbf7/CREDIT.md

No web dependencies or original custom fonts are linked into the native program.
Amiga SDK headers and compiler binaries are supplied separately and are not
redistributed here. FFmpeg/Pillow are build tools, not linked runtime libraries.
