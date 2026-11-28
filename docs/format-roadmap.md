# V1 product direction: artist file manipulation toolchain

2026-11-28 — user clarification; requirements only. Avery creates artwork in existing tools. This project should get artwork out of those tools and into usable digital/physical outputs. Do not turn it into a general editor or rewrite GIMP, Lentigram, Grape or Print Shop 21. User's ordered milestones are SIG fidelity, excellent printing, then unified conversions. P0 release gates apply throughout. See requirements.md and test-matrix.md for task IDs.

## Directional capabilities (not a promise of arbitrary pairwise conversions)

| Format | Current actual support | Proposed V1 input | Proposed V1 output | Boundaries |
|---|---|---|---|---|
| SIG / PMW | Read/render, print, PNG/PDF/SVG export, provisional effects | Complete representative fidelity first | No SIG writing planned | Read-only; preserve original, warn on missing fonts/effects |
| PNG | PMW raster export including physical density metadata; embedded raster support | Common raster image | Lossless PNG | Preserve alpha, physical size and supported color metadata; validate bit depth |
| JPEG | Embedded image decode where supported; no generic open/export UI | Common raster image | JPEG quality selection | Lossy encoding, alpha flattened only explicitly, EXIF orientation and ICC policy |
| TIFF | No generic input/output | Initial documented subset | Initial documented subset | Evaluate codecs/dependencies and installed Windows plugins; test multipage, bit depth, compression; never silently discard pages |
| PDF | PMW PDF export | Render selected pages, print at physical dimensions | PDF, retain vector content when supported | Page boxes, rotation, fonts, color/alpha; clarify whether passthrough or rerender; not PDF editing |
| SVG | PMW SVG export, may embed raster | Supported SVG vector render | SVG with honest vector/raster semantics | Physical units/viewBox, unsupported features, fonts and external resources; no auto-tracing by implication |
| WMF | Embedded legacy WMF subset | Standalone WMF via decoder where supported | Not committed; evaluate later | Handle intrinsic bounds, placeable/non-placeable variants, unsupported operations; no guarantee of roundtrip |
| XCF | None | Investigate visible composite import | Editable XCF output deferred | Layers, masks, modes, profiles; no claim composite retains editability; consider existing GIMP integration before new parser |
| Lentigram project | None; sample expected | Read-only discovery after sample arrives | Deferred | Latest extension reported .lentigram; earlier .lenticular, verify actual bytes and extension. Existing app reportedly saves settings/assets. No native authoring. |
| DNG | None | Deferred | Deferred | Raw sensor data and camera development semantics are out of scope; no decoder or writer commitment |

The matrix describes a proposed direction; exact library support, license obligations, dependencies and deployment must be validated before implementation. Preserve the current C++20/Qt6/libgsf stack unless evidence supports adding a component. Investigate supported Qt image handlers, PDF rendering, TIFF and XCF solutions at implementation time; do not assume an installed codec or full standard support. No web or live repository research was performed for this planning update.

## Shared architecture proposal

Today Output accepts PmwScene; this is not yet a format-neutral application. First finish PMW fidelity and validate precision placement. Then extract only the stable shared geometry/rendering boundary, backed by tests, rather than rewriting existing readers. Adapters expose source identity, detected type, page count, intrinsic physical dimensions if known, pixel dimensions for raster, render capabilities, metadata and warnings. Do not force a PDF, SVG or raster into a fake PMW scene. A renderer accepts a page and explicit coordinate/physical scale; the output layer handles paper placement, rasterization, vector targets or native printing as supported. Keep source parsing separate from export policy. Preserve vector content when available; embedding a raster in a vector container does not reconstruct editable vectors. Preserve original files and never overwrite input implicitly. Treat external references, malformed/oversize inputs, embedded content and resource limits as untrusted; no execution of embedded content.

### Export/print contract

- Open and identify source; show page(s), dimensions and detected format; report unsupported features. For raster, pixel dimensions alone do not imply physical size. Offer a confirmed size/DPI when absent or ambiguous. Orientation must be honored consistently and shown.
- Export dialog offers only implemented source/target combinations. Explicitly select pages, physical size, DPI/resampling when relevant, output quality and transparency/background. Never stretch by default. Print at actual size, separate media/page/placement from artwork scale. Native driver restrictions remain visible.
- Before potentially destructive conversion report losses: layers/editability, pages, vectors, alpha, color space/profile, bit depth, EXIF metadata and precision. JPEG encoding is lossy; raster-to-vector tracing is not part of v1. Retain metadata only where supported and documented; no silent color/size claims. If output format cannot express a source feature, provide a warning or reject rather than silently approximating.
- Choose destination explicitly; prevent overwriting source and prompt on collisions; use atomic output where possible. Original artwork stays intact. Keep CLI for developers, all normal artist workflows in GUI. Optional batch conversion is a later convenience, not a release requirement.

## Work slices and acceptance

1. **P1 SIG:** solve current outlines, ordinary italics, red arched glyphs, CONSUME and SO COOL effects; matching originals and physical artwork tests. Keep verified layout and avoid artwork-specific heuristics.
2. **P2 print:** exact geometry, placement and diagnostics; compare same PNG in IrfanView vs failing app, measure full-sheet registration; investigate supported media and document MG2522 limits. Do not claim unsupported glossy-letter mode works. If a small generic raster proof is needed to isolate print behavior, keep it bounded and test-driven rather than building a full converter prematurely.
3. **P3 conversion foundation:** define page/source adapter and test SIG through it; verify same geometry/warnings. Open PNG/JPEG and export common formats; test alpha, EXIF orientation, profiles, physical dimensions, absent/conflicting DPI; add TIFF supported subset and multipage choices. PDF/SVG input next; preserve or explicitly rasterize vectors and page geometry. Extend standalone WMF as evidence supports, evaluate XCF composite import with real GIMP references. Unified conversion UI should show actual capabilities and losses. Test matrix T13–T16, fixtures F11–F13.
4. **P4 research/deferred:** read-only Lentigram sample inspection, pitch-test workflow and optional direct pitch printing if useful. DNG, editable round-trip, full authoring/interlacing, new session formats and advanced profiles require explicit future prioritization. No new code from this checkpoint.
