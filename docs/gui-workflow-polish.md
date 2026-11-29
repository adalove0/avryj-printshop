# Native GUI workflow polish — after recorded span validation

Base e390f05. User supplied the two current renders and asked to flesh out
more GUIs. This revision develops existing approved review requirements; no
new format or printer-backend implementation. The SIG renderer is unchanged.

| Area | Implemented in code | Still open |
|---|---|---|
| Export | Scrollable controls, direct Batch conversion entry under destination, carries loaded file/source directory/output directory/format/DPI/keep-pixels policy into queue; raster color preview | Batch uses each file's own physical dimensions, not single-export size or profile transformations. Cubic/LoHalo/NoHalo, custom ICC, accurate output size estimates pending. |
| Color | Preview interpreted source vs output-profile conversion, both thumbnail views mapped to sRGB; requires explicit interpretation for untagged input | Not monitor-managed soft proof, printer proof, gamut plot, rendering intent, CMYK or ICC import. Actual export transform unchanged. |
| Precision print | Shared unit preference, editable placement profiles, separate driver settings button reopens native dialog and revalidates geometry | Driver is authoritative. Paper/media/DPI are not overridden. Notes are not saved DEVMODE settings. Independent sampling DPI remains open. |
| Profiles | Save, load, edit/replace by name, delete, use placement without saving; mm offsets and source/anchor stored in versioned local QSettings list; driver reminders editable | No automated native-driver presets, device matching or ICC/paper management. Profile notes may describe unsupported combinations. |
| Multi-item | Synchronized physical size and X/Y scale, shared aspect lock on edit, adjustable snap grid, live fill count within existing 128-item cap, reset restores grid and initial layout | No optimal nesting, automatic rotation, native-driver preset apply or multi-page layout. |

Profile edits persist only on explicit Save/Delete. Applying a profile changes
only application placement settings; actual live driver geometry is always
rechecked before printing. Remembered driver notes are advisory. Reset clears
applied profile and placement; it deliberately does not change driver settings.
Changing a single export's target dimensions is not copied to batch conversion.
No source file is overwritten by these controls.

## Validation

- The new `desktop-workflow` CTest entry uses offscreen QApplication widgets,
  isolated temporary QSettings, and a PDF QPrinter without submitting jobs.
  It covers export reset, batch seed/destination/DPI, linked and independent
  sheet dimensions, grid enable/reset, precision offsets in inches/mm, and
  saving a profile through the editor. The existing artwork-workflow adds
  persistence, duplicate and malformed entry, offset, edit and delete tests.
- Native configure in a clean directory failed at Qt6Config.cmake; Qt6 >=6.5
  development package unavailable in assistant environment. These new tests
  are written but not compiled/executed. Run cmake/CTest on user's Fedora box.
- Independent binary checker, comparison, VIEW probe, registration, simulated
  Windows DLL collector and update-probe tests pass. The paired span fitting
  probe runs against the exact supplied images and supports earlier correction.
- Manual GUI review: try a profile with custom placement in mm, switch to
  inches, apply the saved profile, reopen printer settings and verify clipping
  validation. Add source file in export, open Batch, check carried fields.
  In sheet, set 50%, unlock then alter height, enable custom grid and reset.
  Test the color preview on a tagged PNG and untagged PNG with and without
  source assignment. No actual printer job needed for this first pass.

Do not publish the branch to Avery's automatic update channel until native
build/tests and GUI sanity check. Raw artist material remains private.
