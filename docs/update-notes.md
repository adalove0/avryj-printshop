# Source update — 2026-11-26

## Changes

- Preserve the movable PMW index directory implementation, add observed active
  record marker/id validation and clearer reference errors.
- Split text decoding, graphic decoding, text rendering and graphic rendering
  out of the scene orchestrators. Shared internal headers keep public APIs small.
- Add group child table traversal (flattened absolute coordinates, max depth 32),
  provisional independent lines, reversed scene paint order, DIPL reflection
  detection, two-stop gradient decoding, and basic Headline text/font extraction.
- Preserve existing text formatting resolver. Optimize sequential span lookups
  when shaping cached fragments and set the Qt line width explicitly.
- Correct CLI graphic diagnostics: vector records were previously nested inside
  the raster-only branch. Add warnings and export options.
- Add full-paper/canvas physical output API and PNG, PDF, SVG, QPrinter backends.
  Preview displays full paper. Desktop export/print and document information
  are wired to this API; no debug boxes in output. Exports are atomic via QSaveFile.
- Reject unreasonable raster allocations (512 MiB), invalid DPI and paper/print
  area mismatches. Require explicit consent for known fidelity issues.
- Add CTest synthetic output and corpus smoke tests, independent Python research
  checker, and format documentation.

## Verification actually performed

Independent Python checker on the original four fixture ZIPs plus CONSUME.sig:
94 documents, 5109 active records, 922 linked arrays, 49 text layouts, 57
paragraphs, 98 drawable entries (4 inside groups), 32 Path records, 1 gradient,
7 DIPL images (2 reflected), 9 Headline records; zero failures. Also checked
paper/canvas/margin arithmetic, 16.16 fixed point and group/table boundaries.
This verifies binary interpretations, **not** native C++ compilation or visuals.

Native build could not be configured: the execution container has no Qt 6 or
libgsf development packages, and apt could not resolve deb.debian.org. No C++
test or rendering claim is made. Run CMake and CTest locally before using this
update for artwork. The source archive and patch intentionally omit fixture
media, original software and fonts.

## Known gaps / deliberate decisions

- Current model remains PMW-specific; a format-independent document API and
  `.lentigram` support are deferred rather than introducing a premature rewrite.
- Actual group hierarchy is flattened for drawing, not retained as editable tree.
  The reverse stacking convention, arbitrary nested transformations, and mirror
  axes need reference-image verification.
- Lines, strokes, gradients, headlines and shadows are not faithful yet. Shadows
  are flagged but not drawn; gradient direction is horizontal approximation;
  headline shapes/warps are ordinary fitted glyphs, not the original effect.
- Original symbol-font mapping, exact glyph metrics, other named styles, and
  physical margin order for asymmetric paper are not established. Ordinary text
  is warned as unverified even with matching installed fonts.
- Raster stretching and reflection are implemented provisionally; crop handling
  is not. Unknown scene types and unsupported graphics are reported.
- Physical PDF/SVG rounding, printer driver scaling and real calibration must be
  checked on actual hardware. There is no silent fit-to-page behavior.
- This is an engineering preview, not a production-hardened reader for hostile
  files. No proprietary installation files or bundled fonts are distributed.

## Second comparison update

The supplied v2 exports show correct stacking and compound-mask composition,
and the missing-family warnings have cleared. The primary remaining visible
errors are text warping, stroke appearance, and headline face selection.
Decode the two named text deformation records; add an approximate vector
arch renderer and preserve raw data. Decode candidate headline style and
stroke fields; render candidate outline modes, request synthesized styled
faces, and expose raw fields and unsupported warp IDs in diagnostics.
The original curve control-point algorithm, headline preset 59 and secondary
appearance blocks are unresolved. The CONSUME background is still upright;
no italic attribute has been established for that text. The synthetic arch
test is added but not executed here; Qt/libgsf development packages remain
unavailable. No font files or user artwork are bundled.

## Envelope and headline appearance refinement

Replace the named arch approximation with candidate recorded cubic/line
boundaries for the two verified presets, retaining the previous fallback.
Reduce scaled text outline width provisionally. Decode secondary headline
fills and effect displacement; implement approximate taper for preset 59
and layered extrusion for mode 1/5. All remain fidelity warnings. No
font-specific italic override is introduced: the CONSUME background
slant is still not explained by its explicit formatting chain.
Independent corpus checker validates the new field layouts; native Qt
build and visual comparison are outstanding.
