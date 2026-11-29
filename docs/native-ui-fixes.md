# Native UI review — 2026-11-29

Base: 546eacd, preview-first workflows. The artist/developer supplied actual native screenshots and ten reports. This is a corrective implementation, not an additional design prototype. The new C++ changes require native compilation and acceptance.

| Report | Change / acceptance |
|---|---|
| Home picker forgets last directory | Save workspace/lastDirectory via QSettings; reopen last existing folder, otherwise home. Both Open entry points use it. |
| Enter in grid triggered unintended print | Remove default/auto-default buttons, suppress Return/Enter in both print dialogs and their buttons. Numeric editors still commit their values. Explicit button activation remains. New ready-PDF keyboard regression. |
| Grid not visible | Separate Show gridlines from Snap drag to grid; live spacing overlay, decimated for legibility at dense zoom; snapping uses exact spacing. |
| Batch skips JPEG/TIFF | Read JFIF absolute density, baseline TIFF/EXIF IFD0 rational resolution with explicit units. JFIF/EXIF conflicting by more than 1% require confirmation; EXIF quarter turns swap axes. BigTIFF and unsupported metadata remain unverified. Batch defaults to prompting in place, optionally use suggested size or explicitly skip. Reuse confirmed sizes for unchanged files in the session. SIG warnings get a one-time batch decision. |
| Export left panel cuts off controls | Wrap labels above fields, split DPI presets into two rows of three, reduce combo width requirements; vertical scrolling and horizontal fallback for unusual display/font sizes. |
| Color preview unclear | Both views converted to sRGB for a common comparison; selected output transform is real, not a printer proof. Show whether a conversion is selected, percentage of nontransparent thumbnail pixels with >2 RGB levels difference, and amplified difference view. Cannot represent colors outside sRGB or infer printer gamut. |
| Single print buttons overlap text | Missing QDialogButtonBox layout insertion corrected. |
| Single print scale | Explicit uniform percentage, defaults to 100%; Fit within printable area is an explicit shrink action and centers the canvas. Geometry and painter use the same factor; full paper margins scale with it. No implicit fitting. |
| Save scaling in profiles | Persist factor with placement; older entries default to 100%. No change to actual driver presets. |
| Windows Copy.cmd / existing desktop path | Exact cause unknown from report; stage logs added, shortcut installer rejects directory at .lnk path rather than deleting anything. Need actual log if repeated. |
| cygpath missing in build | Confirmed shell bug: path conversion inside smoke test after PATH was restricted. Precompute both raster paths before restricted PATH. Preserve staged validation and rollback. |

Supplied repository's JPEGs independently inspected with Pillow: number 1 and number 3 are 1125x1500 and JFIF 150 DPI; number 3 includes EXIF orientation 6. Number 2 is 1980x2640 and JFIF 96 DPI. These are explicit declarations, not proof of the intended or physically measured print size. User can deliberately change scale or export dimensions. No changes to PMW rendering.

Native acceptance: compile all four CTest suites; check each print dialog with a PDF output destination before hardware use, including Enter on grid and scale; confirm visible controls at the supplied window sizes; open tagged JPEG and run batch conversion with untagged inputs; save/reload profile with non-100% scale; repeat Windows package/install and capture full failure log if any. Print a 100% calibration square again before relying on the modified precision path.

Independent verification: `tools/verify_binary.py tests/fixtures` (95 documents, 5317 records, zero failures), comparison tests, Windows DLL collector and update-check simulations, restricted-PATH packaging simulation (`bash tools/test_build_windows_smoke.sh`), and shell syntax/diff checks. The simulation is not a native Windows deployment. Native CMake configuration fails at missing Qt6Config.cmake in the assistant environment.
