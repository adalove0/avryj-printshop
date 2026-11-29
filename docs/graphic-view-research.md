# Graphic VIEW research and next evidence pass

2026-11-28. Based on native-tested `e67db47` (Ada reports Fedora configure,
40/40 build steps and artwork-workflow, output-geometry, pmw-corpus all passing;
5.30 seconds for CTest). Assistant has not independently executed that native
build. The user's regression script stopped before rendering due to missing
Pillow. No new native code or renderer change in this research commit.

## Reproduce without Print Shop or Qt

```
python3 tools/probe_graphic_view.py
python3 tools/test_probe_graphic_view.py
```

The report `build/research/graphic-view.json` inventories every allocated
Path and Headline graphic in the 95 distinct supplied SIG documents,
including inactive-in-scene records. `probe_graphic_view.py` uses the existing
independent research CFB reader and does not replace production parsing.
Fields named for their offsets deliberately do not assert semantics.

## Shared shadow controls

For both Path and Headline the terminal section directory contains `WEIV`
and `CODC`. `VIEW+0xb0` is 1 in exactly two of 48 allocated graphics; both
are the explicitly named shadow controls. It is 0 in every other examined
record. Across all 46 scene-referenced instances, it agrees with the state
of bit 16 of the u32 scene field at +0x60. Both controls have scene field
0x00010000. The bit and byte appear to be correlated shadow enable flags.
This does not establish behavior for other graphic subtypes or presets.

| Specimen | VIEW b0 | f32 b1 | f32 b5 | f32 b9 | CDOC u16 98 |
|---|---:|---:|---:|---:|---:|
| rect_green | 0 | 0.07999 | 0.7854 | 1.0 | 0 |
| rect_shadow | 1 | 0.75 | 0.7854 | 0.65 | 0 |
| headline_plain | 0 | 0.08 | 0.7854 | 1.0 | 0 |
| headline_shadow | 1 | 0.86 | -0.0 | 0.65 | 4 |
| headline_outline | 0 | 0.08 | 0.7854 | 1.0 | 3 |
| CONSUME | 0 | 0.08 | 0.7854 | 1.0 | 3 |
| SO COOL 0x8d (not referenced) | 0 | 0.24999 | 2.49824 | 1.0 | 6 |
| SO COOL 0x90 (referenced) | 0 | 0.25 | -3.14159 | 1.0 | 5 |

`b1`, `b5`, `b9` are **unaligned** little-endian floats. The second looks like
an angle in radians; the third is a plausible opacity/intensity parameter.
Do not assume the first is a distance in inches, points or fraction of bounds.
The remaining bytes differ too (raw hex retained by probe). The Head section
of the plain/shadow headline control has no differing decoded effect or font
style fields: differences at Head+8 and +0x34 are small opaque words; these
could be bookkeeping/padding. This is evidence for a shared graphic-level
shadow independent of the secondary headline fill/effect. It is **not** proof
that CONSUME's apparent edge shadow uses that facility: its flag is zero and
its candidate stroke kind is 17. Do not globally replace its outline with a
shadow based on this observation.

Existing scene warnings already cover the nonzero scene flags. The ordinary
shadow remains unsupported; no invented rendering formula added.

## VIEW dimensions and SO COOL displacement

All 46 referenced Path/Headline records have scene unrotated bounds dimensions
at scene +0xb8 consistent with `1.25 * VIEW f32(+0x370/+0x374)` (absolute error
less than 0.02 native units on both axes). This includes the two shadow
controls and both artwork documents. The VIEW scale is not a reason to shrink
all content by 20%; it is a unit relationship consistent across records.
The four subsequent floats at +0x378 are retained for transform study.

Visible SO COOL 0x90: VIEW width 3636.8003, height 2180.0005; scene
unrotated 4546 x 2725; VIEW linear matrix approximately
(0.953520, -0.301329, 0.301329, 0.953520), consistent with the scene rotation
of 0.306086 radians. The unreferenced 0x8d has VIEW width 4839.2002,
height 1317.6006 and a different rotation. Its Head secondary displacement
(-999,-749) and visible 0x90 displacement (-1413,0) point along the directions
of the VIEW b5 angles if interpreted as X-right, Y-down (`x=cos(theta)`,
`y=-sin(theta)`), within quantization. This suggests shared angular information
but **does not establish the displacement magnitude, mapping or rendering**.
Both records have VIEW b0=0. Keep the ordinary shadow separate from extrusion.
Both cigarette variants contain these records; only 0x90 is drawn.

## Ordinary typography

`abc_italic_b.sig` has attribute 0x0009 on and off in its format array;
`abc_all_bold.sig` has 0x0008 on. CONSUME background layout 0x32 has 4608
UTF-16 units and only attributes 0x000f, 0x1000, 0x0002, 0x0000 in its
format array. The selected font record 0x53 names `Hanken Grotesk ExtraBold`;
the paragraph default is Comic Sans MS. No stored ordinary italic toggle
appears. Font face/style resolution is worth checking before hypothesizing
an extra shear parameter. Font metadata preceding the name varies between
controls and is not established to encode slant. A genuine original export
with the correct fonts is still needed for quantitative visual fidelity.

## Next low-effort native evidence

Run the two-artwork regression after installing Pillow; the v3 comparison
is change detection, not a fidelity score. The separate collector requires
no Pillow and renders 13 existing controls and artworks with the current
native CLI (scene, layout, warnings, PNG at 180 DPI). It includes source and
CLI hashes, checkout revision (not proof of binary build revision), fontconfig
matches when available, and VIEW evidence. It refuses a nonempty output
folder. Fontconfig matches are supporting evidence, not proof of Qt's face
selection. No new original documents or printer interaction needed.

```
python3 tools/render_regression.py
python3 tools/collect_fidelity_evidence.py
zip -r /tmp/avryj-fidelity-evidence.zip build/visual-regression build/fidelity-evidence
```

Next research order: inspect corrected borders and layout differences; use
controlled native renders and original references to separate effects from
font differences; infer shadow magnitude and gradient mapping only from
sufficient evidence. Defer new XP fixtures until needed. Native GUI, Windows,
new printer behavior and SIG fidelity remain unverified by this CTest pass.
