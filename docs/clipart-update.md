# Clipart and wordart update

Apply this patch over the previous `printworks-updated-src.zip` tree.
No new dependencies are required. Adds a bounded, native WMF polygon
interpreter, original embedded bytes preservation, vector playback,
headline gradient decoding, a warp-kind diagnostic, and a synthetic WMF
unit test. Unsupported embedded image formats now produce warnings and
placeholders rather than aborting the entire document (malformed PMW
record references can still fail).

Verification: `tools/verify_binary.py` passed 96/96 files; the separate
`tools/verify_wmf.py` verified 18 embedded WMF records (9 unique), 908
polygons and 68,120 points, plus 42 gradient stops in 7 active headlines.
An independent SVG/Cairo implementation was compared with Inkscape's
WMF imports at 400 pixels wide (0.10–0.93 mean RGB error out of 255).
No native C++ compilation was possible here: Qt6 and libgsf development
packages are absent. Run `cmake --preset debug`, `cmake --build --preset
debug`, and `ctest --preset debug` locally. The native C++ unit test is
supplied but not executed. The reference artwork is not included.

The current renderer intentionally warns about WMF stroke and crop
semantics, gradient orientation, and headline warps/effects. This update
is not a full WMF engine or faithful WordArt implementation.
