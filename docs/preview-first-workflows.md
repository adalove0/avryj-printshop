# Preview-first workflows (development update)

User feedback: the native application is difficult to navigate; print opens the
system dialog, and most workflows do not feel preview-led. The reviewed HTML
prototypes are design references, not native screenshots. This update addresses
navigation and visible previews before adding more formats or settings.

- Workspace: Open, Export, Print preview and Sheet layout buttons above artwork.
- Ctrl+P and File > Print preview open the application placement screen directly.
  Printer settings opens the OS dialog only when requested; then the preview
  is recalculated. A destination is required before submission. The old strict
  full-document print path remains as File > Original document print (native dialog).
- Single print: large side-by-side preview and placement settings. A rejected
  plan shows requested artwork clipped to the page and a red outline, instead
  of hiding the artwork. Submission still rejects invalid plans.
- Sheet layout: open before printer selection; select printer settings within
  the layout and recalculate printable geometry without automatically changing
  item dimensions or positions. Red outlines show out-of-printable-area items.
- Export: persistent bounded preview beside controls, including chosen source
  area, aspect changes, thumbnail color transformations and raster alpha display.
  It is not a pixel-level resampling preview, actual codec output, printer proof,
  or calibrated display. Equal-proportion changes fit the same viewer but the
  numerical dimensions update. Full image allocation is avoided for the preview.
- Batch: select a queue item to see a source thumbnail and dimensions. This is
  not an output conversion preview; reading large source files can take time.

Native preview assertions were added to desktop-workflow. Local CMake config
failed before compilation (missing Qt6Config.cmake), so they are unexecuted.
No SIG rendering or print backend changes were made. No driver bypass, independent
DPI control, multipage support, or pitch testing is introduced here.

Acceptance: open existing SIG, Ctrl+P without any printer installed, inspect visible
artwork, adjust source/placement, open Printer settings only by request, cancel
without submitting. Repeat for Sheet layout, change sheet size in driver, verify
item dimensions are unchanged. Export and change source area and aspect ratio,
check preview and numerical dimensions; select existing batch items. No new XP
fixtures or hardware print jobs required for this interaction check.
