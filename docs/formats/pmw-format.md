# PMW / Print Shop 21 reverse-engineering notes

Status: empirical specification for the 94-document local corpus, not an official
format specification. Offsets are hexadecimal unless otherwise stated; integers
are little-endian. Unknown fields must not be treated as constants. Original
fixtures, fonts, artwork and application binaries are not redistributed here.

## Container and record storage

The `.sig` files in this corpus are OLE compound files (CFB). Read the stream
named `PMW Document`; the `Contents` stream is not the document itself.
The PMW stream starts with `PrintMaster Gold Document` and, in the observed
files, the four following bytes are `0d 0a 1a 00`.

| Stream offset | Meaning |
|---|---|
| 0x29 | declared stream size, u32 |
| 0x37 | index directory payload offset, u32 |

A record header precedes a record payload by eight bytes: marker u8, payload
length u24, identifier u32. Marker 2 denotes active records, marker 3 indexes,
marker 4 the index directory. Other/unindexed regions can retain deleted data.
The index directory is 68 bytes: four bytes of unknown meaning followed by
16 u32 index pointers. Its location is *not fixed*: it is 0x43 for 89 specimens
and 0x7017 for five image specimens. Index payloads are 384 bytes, containing
64 entries `{u16 type, u32 payloadOffset}`. Type zero is unused. The index
header id equals its zero-based directory slot. Active record ids in the corpus
are `64 * indexSlot + entrySlot + 1`; they are not stable across saves.

| Type | Observed role |
|---|---|
| 0x02 | page geometry (record id 2) |
| 0x03 | font family record; name byte count u16 at 0x0c, bytes at 0x0e |
| 0x04 | scene table |
| 0x05 | raster metadata, image-data id at 0x06 |
| 0x0b | embedded image bytes |
| 0x12–0x1d | alternating array descriptor/block types |
| 0x1e | text resource |
| 0x1f | text layout |
| 0x20 | named paragraph style |
| 0x22 | graphic data (`Path`, `DIPL`, `Headline`) |

## Linked arrays

Descriptor types 0x12, 0x14, 0x16, 0x18, 0x1a, 0x1c correspond to observed
element sizes 4, 2, 32, 20, 36, 44 respectively. Blocks have type descriptor+1.

| Descriptor offset | Field |
|---|---|
| 0x00 | u16 header size 20 |
| 0x02 | u32 element size |
| 0x06 | u32 total count |
| 0x0a | unknown u32 |
| 0x0e | first block id |
| 0x12 | allocation parameter |

Blocks: u16 header size 12 at 0, u32 element size at 2, u32 count at 6,
u32 next block id at 0x0a, elements at 0x0e. Follow the ids, concatenate only
counted elements, ignore allocation padding, reject cycles and size mismatches.

## Physical page geometry

The one-inch square and paragraph-spacing tests establish 1800 native units
per inch (25 per typographic point). Paper and effective artwork canvas are
separate. The page record contains:

| Offset | Field |
|---|---|
| 0x04 | u16 orientation (0 tall, 1 wide) |
| 0x0a, 0x0e | i32 artwork canvas width/height in native units |
| 0x12 | scene record id |
| 0x68, 0x6c | nominal paper width/height in unsigned 16.16 inches |
| 0x86, 0x8a | repeated nominal paper dimensions in observed records |
| 0xc0–0xcc | four u32 effective margins, unsigned 16.16 inches |

Landscape swaps the nominal dimensions, not the stored canvas width/height.
The assumed left/top/right/bottom ordering of margins is provisional: all
measured specimens have symmetric margins. Paper and canvas differ by these
margins to within integer quantization. Never stretch the artwork to fill a
physical page by default. `1x1_filled_rect.sig` has a 1800×1800 native-unit box.

## Scene objects

A scene entry is `{u16 type,u32 payloadLength,payload...}`. Offsets below are
relative to the entire entry, including its six-byte header. Type zero with
length zero ends the table. 0x0fa0 and 0x0fa1 are non-artwork entries.

| Entry offset | Field |
|---|---|
| 0x08 | f64 rotation radians; Qt angle = negative degrees |
| 0xa8 | transformed bounds (four i32 L,T,R,B) |
| 0xb8 | original bounds (four i32 L,T,R,B) |
| 0xe0 | graphic/text record id for types 0x16/0x0e |

Type 0x0e is text, 0x16 graphic, 0x0b independent line, 0x05 group.
The real CONSUME and cigarette artwork establish that stored drawable objects
are painted in forward order (later objects overlay earlier objects). The earlier
interpretation from overlap specimen names was wrong. The cigarette green oval
is a two-subpath compound path, with the smaller ellipse cutting a hole via the
odd-even fill rule. It is not a clip region attached to the WMF.

In both group fixtures the child table starts at entry+0xf0. Its two children
already have absolute positions and carry the group's rotation; applying that
rotation again would double-transform them. The current reader flattens groups,
retaining depth, and bounds recursion at 32. Arbitrary nested group semantics
remain unknown. The single line fixture has a 1800×1800 diagonal box; endpoint
orientation and exact stroke fields are unresolved, so the line preview is
explicitly approximate.

## Text storage and formatting

Text layout 0x1f references resource 0x1e at +2, line array 0x1c at +0x12,
fragment array 0x16 at +0x16. Resource references UTF-16LE text array 0x14 at
+4, formatting array 0x18 at +8, paragraph array 0x1a at +0x0c.
Offsets/counts are UTF-16 code units, not Unicode scalar or grapheme counts.

Paragraph (36 bytes):

| Offset | Field |
|---|---|
| 0x00 | character count |
| 0x04 | named style record id |
| 0x08 | length using initial formatting |
| 0x0c | local formatting root |
| 0x1c | initial formatting root |
| 0x20 | resolved default font record id |

Both roots are one-based indexes into the formatting array, not PMW record ids.
Formatting entry (20 bytes): u32 span length at 0 (not meaningful for initial
entries), u32 next index at 4, u16 attribute at 8, u16 unknown at 0x0a, u32
new value at 0x0c, u32 previous/auxiliary value at 0x10. Zero next means end.
Apply initial entries, emit initial span, then apply each local entry and emit
its span. Zero-length entries change state without consuming characters.
Unused array entries may remain after edits. Do not apply unreachable entries.

| Attribute | Value |
|---|---|
| 0x0000 | font record id |
| 0x0002 | point size, unsigned 16.16 |
| 0x0008 | bold |
| 0x0009 | italic |
| 0x000a | underline |
| 0x000f | color: inverted BGR bytes in low 24 bits |
| 0x1000 | alignment; 1 center, 2 right, 3 justified |
| 0x1002 | line-spacing multiplier, 16.16 |
| 0x1007 | spacing after paragraph, 16.16 inches |

The observed `Pos` named styles have size 36 pt at style record +0x64 (16.16).
Other named styles and defaults are not fully decoded. The inherited font is
resolved from the paragraph, not hardcoded. `abc_bold_red_b.sig` confirms
zero-length transitions, and `abc_overlapping.sig` confirms overlapping states.

Visual line (44 bytes): character count +0, fragment count +4, baseline +8;
other metrics +0x0c..+0x18 are provisionally named. Fragment (32 bytes): count
+0, kind/flags +4, horizontal offset +8, advance +0x0c. Ordinary text has
low 16 bits 0, whitespace 1, and zero-count terminators 4. High bits can carry
flags (0x00200000 appears in wrapped text). Every paragraph, line and fragment
count sums correctly in the corpus. Cached positions already include alignment
and line/paragraph spacing, so the renderer does not apply them again.

Symbol fonts need original glyph mapping. In the consume symbol test, stored
`þ` in PressWriter Symbols means trademark, `ß` means a nuclear symbol, and
`test` in Webdings represents glyphs, not the literal word. Preserve the font
and raw Unicode values. Do not replace those code points globally.

## Graphics

### Paths

Type 0x22 records with `Path\0` at +0x7c have a six-entry, 32-byte-per-entry
section directory at their end. Section offset/length are u32 at entry+12/+16;
offsets are relative to graphic+0x78. Tags are stored reversed: `CODC`, `WEIV`,
`SREV`, `HTAP`, `PORP`, `PMOC`. Relevant section headers contain `5DSPCODR`
at +0x0c. The observed PATH section stores command count u32 at +0x38, then
u16 opcodes/operands at +0x3c, then u32 point count and pairs of f32 coordinates.

| Opcode | Operation |
|---|---|
| 0 | move to one point |
| 1 | close subpath |
| 2 | next u16 is line segment count |
| 3 | next u16 is cubic curve count, three points per curve |
| 4 | end |

After points are 24 bytes of intrinsic extents/unknown fields, then six f32
transform parameters. First four extents are i32 maxX,maxY,minX,minY. The current
renderer maps into the original scene bounds, inverting y; full matrix semantics
remain unresolved. 32 path records pass command/point consumption checks.

PROP section +0x38: fill kind u32. 0 none, 1 solid (three u16 RGB at +0x3c),
2 gradient. The one gradient specimen contains stop count u32 +0x88, followed
by 14-byte stops (three u16 RGB, f32 midpoint, f32 position). Current horizontal
linear interpolation is an approximation; original direction and midpoint
semantics are unknown. For solid fills, stroke kind/width are at +0x42/+0x44;
for no fill at +0x3c/+0x3e. RGB bytes follow. Stroke width units remain unknown.
The scene flags at +0x60 differ in the shadow fixtures; effects are not rendered.

### Raster images

Graphic+0x78 `DIPL`, metadata id +0x7c; metadata+6 refers to image data record.
Image data starts at 0x0a+pathLength (u16 at +8), byte length u32 at +4;
header-size u16 at +0 is 6. Two initial fixtures were byte-identical to their
source BMP/JPEG. The 8-entry DIPL directory includes `WEIV`; four f32 linear
matrix terms at VIEW+0x3d8. Determinant distinguishes reflections (two specimens).
Current renderer treats negative determinant as horizontal reflection before
scene rotation. Rotation/stretch use scene bounds. Cropping, alternate reflection
axes and full affine transforms are not verified.

### Headline / wordart

`Headline\0` at graphic+0x7c. Four-entry terminal directory with `daeH` third;
section offsets relative to +0x78. Head+0x38 is font string length, +0x3c font
bytes, terminated by NUL. In all nine records the text suffix is preceded by
u32 0xffff and u32 length including NUL, followed by 40–43 bytes of trailer.
The implementation searches a bounded suffix for a unique match. For the six
fixed-layout solid variants (262 bytes after the font), RGB u16 begins at
font-end+0x44. This includes `headline_red.sig` and `headline_comic_sans.sig`.
The long `CONSUME` headline and accidental wordart have variable effect blocks;
text/font can be recovered, but colors and effects are not yet understood.
Current preview fits ordinary glyph outlines into the bounds, with a warning.
Curvature, outlines, gradients, shadows and original glyph geometry remain open.

## Validation and limitations

Run `python3 tools/verify_binary.py <paths or archives>` independently of Qt.
The research checker supports the observed regular CFB streams, not arbitrary
CFB variants. It is not a hardened untrusted-file parser. Native Qt tests use
libgsf and the production parser. No reference renders have been supplied, so
binary invariants do not establish visual fidelity. Do not treat an export as
print-calibrated merely because the geometry is in millimeters.

## Placeable WMF clipart (real artwork batch)

DIPL -> type 0x05 -> type 0x0b is not raster-specific. Nine distinct
embedded assets in the two cigarette posters start with the placeable
WMF key `d7 cd c6 9a`. Their original filenames point to both Print Shop
clipart libraries and imported WMFs. The files contain full metafile
bytes, not just catalog references. Each poster has ten WMF object
references, nine distinct data records, two Paths, three text objects
and one displayed Headline (one additional active Headline record is
not referenced by the drawable scene).

The new interpreter is based on the standard Microsoft [MS-WMF]
specification (https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-wmf/),
not an assumed proprietary bitmap layout. Observed operations are
window origin/extent, anisotropic mapping, solid/null pen and brush
creation, select/delete object, polygon fill mode, polygon and EOF,
plus background/stretch/text-alignment state irrelevant to polygons.
The object table uses the lowest free slot. Polygon point pairs are
signed little-endian 16-bit x/y; window parameters are y/x. Negative
window extents are meaningful. WMF COLORREF stores RGB bytes in that
order. Each polygon has its own selected pen and brush. The decoder
preserves the source bytes and rejects unsupported operations without
executing them. It does not implement arbitrary WMF/EMF, bitmap
operations, clipping, fonts, complex mapping modes or native GDI.

An independent SVG/Cairo rendering of all nine assets using the same
window mapping was compared against Inkscape WMF imports at width 400;
white-composited RGB mean absolute errors ranged from 0.10 to 0.93
on the 0–255 scale. This validates the candidate mapping in isolation,
not Qt rendering or final PMW object placement/crop effects.

## Headline gradient fills (real artwork batch)

Offsets in this subsection are relative to the end of the font name
(including its NUL terminator) in the Head section. `+0x40` u32 is the
observed fill kind (1 solid, 2 gradient). The gradient variants have a
u32 stop count at `+0x90`, with stops starting at `+0x94` (14 bytes each:
three u16 RGB channels, float midpoint, float position). Seven active
headline records across the corpus have six stops each, including the
CONSUME rainbow and SO COOL gradients. `+0x26` u16 is a warp-kind
candidate: 0 for plain and 2 for the curved controlled specimen and
SO COOL. The stops are decoded; gradient direction, outlines,
warping, shadows and exact font geometry remain provisional. Do not
consider a structurally successful decode a faithful reference render.

### Comparison-driven findings

Two fitted cigarette titles have resource +0x14 values 0x458e0 and 0x421da
(candidate 16.16 vertical scale, 4.347 and 4.132), +0x18 = 0x10000,
and nonzero +0x1c (possibly horizontal scale). Their baseline/ascent values
are 4325 and 4125 native units. The ordinary 36-point Comic Sans specimens
have far smaller ascents. The renderer applies the candidate vertical scale
and fits fragment advance to the cached width. This is a provisional geometry
reconstruction, not a verified exact font metric algorithm.

The red titles have attributes 0x10 (candidate outline color), 0x11 (=1,
candidate enable), 0x12 (=786 or 491, candidate 16.16-inch width), and 0x14
(unresolved). Outline rendering is provisional. Headline gradient angle
candidate at font-end+0x4e is float -0 in CONSUME and pi/4 in SO COOL.
The gradient is applied in object coordinates rather than anisotropically
scaled glyph coordinates. Angle convention and extent are provisional.

### Second reference comparison: text deformation and headline styles

The two fitted red titles reference type 0x0e records from their text layout
(type 0x1f) at +0x6c, with name length u16 at +0x8e of the deformation record
and Latin-1 name at +0x90. The observed names are `Arch Up` and `Arch Down`.
Their raw control data is preserved. A provisional parabolic envelope uses
30% of the object height for vertical deformation; this is a visual model,
not a decoded original curve. The current implementation uses shaped glyph
outlines for uniform, non-underlined fragments; other formatting stays flat.
The outline color value 0xffffffff is treated as an unresolved/default color
and rendered black provisionally rather than white, based on the reference.
The outline width is scaled with the fitted text on the warped path branch.

Headline fields relative to the font-name end: +0x02 and +0x04 are u16 candidate
weight and slant fields (1/2 for CONSUME and SO COOL, 0/0 in the plain controlled
specimens). Request demi-bold and italic for 1/2; the exact mapping and face
availability remain unverified. +0x28 is a candidate warp preset ID (59 for
SO COOL, 64 for controlled curved headline, 70 for accidental wordart).
No headline warp geometry is inferred solely from these IDs.
A candidate stroke block starts at +0x4a after a solid fill, or at
+0x94 + 14*stopCount after the observed gradient. It contains two u16 fields
and RGB16 color. Plain headline: 1/1; outline fixture: 4/3, white;
SO COOL: 2/3, black; CONSUME: 17/0, black. The renderer approximates outlines
for 2, 4, and 17 with object-relative width; exact units and semantics remain
unknown. Other effects, including second gradient blocks, are not decoded.

### Named text envelope (candidate geometry)

For observed `Arch Up` and `Arch Down` type 0x0e records, the top edge
starts at 0x0a and the reversed bottom edge at 0x4e, each with signed
32-bit x/y values on a 0–1000 domain. Up: top line (0,0) to (1000,0),
bottom cubic (1000,1000), (700,300), (300,300), (0,1000). Down: top
cubic (0,0), (300,700), (700,700), (1000,0), bottom line (1000,1000)
to (0,1000). The final lower Y in Down has a high word of 2; its
low word gives 1000, and the high word is unresolved. The implementation inverts cubic x and interpolates y
between boundaries; exact original glyph mapping is unverified.

### Headline secondary effects

Observed secondary fill begins 36 bytes after the primary stroke block.
It uses the same solid and multistop fill layouts as the primary fill.
The following candidate effect block starts with two u16 mode fields
and two signed i16 displacements. The active SO COOL record contains
mode 1/5, displacement (-1413,0), and orange-to-white stops. Rendering
uses a provisional normalized displacement and layered vector underlay.
Preset 59 uses a visual taper hypothesis, not recovered preset geometry.
Other preset definitions remain unknown.

### Path stroke units (2026-11-28 update)

For observed Path stroke kinds 1 and 6, after the fill, the u16 raw stroke
width is now interpreted as typographic points (25 native units per point).
RGB is 8-bit at stroke+4, distinct from the 16-bit solid fill. A width-6
brown outline in the cigarette artwork is about 12 pixels across in the
original 150 DPI PNG, consistent with 6 points (12.5 pixels). Width zero is
still rendered as a cosmetic hairline. This is strong empirical evidence,
not a complete stroke specification; caps, joins, transforms and exact
physical behavior remain to be checked. See `docs/fidelity-backlog.md`.

### Current headline geometry research (2026-11-29)

The earlier gradient-angle and envelope descriptions are historical: the
current implementation uses positive sine for the headline fill angle,
serialized gradient span at font-end+0x52 times 1.25 (validated for SO COOL),
and centered taper for preset 59. Ordinary Arch Up/Down uses the candidate
recorded cubic boundaries rather than the earlier parabolic approximation.
See `headline-gradient-research.md`, `headline-span-research.md` and
`headline-centered-taper.md`. None of these establishes all preset geometry.
The new `headline-effect-geometry.md` documents the duplicate signed pairs at
secondary-effect+0x04/0x06 and +0x24/0x26 and doubles at +0x08/+0x28.
Depth, face/effect allocation, Y-axis sign and double semantics remain open.

### Controlled XP headline lab follow-up (2026-11-29)

See `../headline-lab-results.md` for 47 matched specimens and measured interpretations. Head font-tail +2=1 bold, +4=2 italic, +0x36 warp checkbox. Shape 2/32 and 2/33 are mirrored centered taper controls (~0.542 short-edge ratio). Mode 1/5 depth fits inside saved rectangle, not added outside; signed displacement magnitude is still provisional, width doubling leaves left inset essentially unchanged. Outline mode 17/0 is the final edge preset; mode 2/3 the fourth first-row preset. VIEW shadow float +0xc3 softness, RGB16 at +0xbd, +0xb9 opacity-like (not direct alpha), +0xb5 radians. Character outline 0x12 may be 16.16 points (8pt=524288) or preset-relative (medium=786 with 0x11=1); prior universal inch interpretation superseded. Arch Up header selector 1 or 2 observed; straight edge second Y low 16 bits, unrelated following bytes; cubic points unchanged. Gradient type 3 linear (reflected uses 3 stops), type 1 radial. These are empirical control mappings, not proof of exact paint semantics.
