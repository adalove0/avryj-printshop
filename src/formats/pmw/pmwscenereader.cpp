#include "pmwdecode_p.h"
#include <QtMath>
#include <cmath>
#include <utility>

namespace {
using namespace avryj_printshop;

QRectF readBounds(
    const BinaryReader &reader,
    qsizetype offset)
{
    const double left   = reader.i32(offset);
    const double top    = reader.i32(offset + 4);
    const double right  = reader.i32(offset + 8);
    const double bottom = reader.i32(offset + 12);

    return QRectF(
        left,
        top,
        right - left,
        bottom - top
    );
}


} // namespace

namespace avryj_printshop {

double PmwSceneObject::rotationDegrees() const
{
    return std::remainder(
        -qRadiansToDegrees(rotationRadians),
        360.0
    );
}

PmwScene PmwSceneReader::read(
    const PmwDocument &document)
{
    using namespace pmw_detail;
    PmwScene scene;

    // Decode page geometry.

    const auto &page = requireRecord(
        document,
        0x02,
        0x02
    );

    BinaryReader pageReader(page.payload);

    scene.pageSize = QSizeF(
        pageReader.i32(0x0a),
        pageReader.i32(0x0e)
    );

    if (scene.pageSize.isEmpty())
        throw std::runtime_error(
            "Invalid page dimensions");


    constexpr double FixedPointToMm =
        25.4 / 65536.0;

    scene.landscape =
        pageReader.u16(0x04) == 1;

    scene.paperSizeMm = QSizeF(
        pageReader.u32(0x68) * FixedPointToMm,
        pageReader.u32(0x6c) * FixedPointToMm
    );

    if (scene.landscape)
        scene.paperSizeMm.transpose();

    scene.marginsMm = QMarginsF(
        pageReader.u32(0xc0) * FixedPointToMm,
        pageReader.u32(0xc4) * FixedPointToMm,
        pageReader.u32(0xc8) * FixedPointToMm,
        pageReader.u32(0xcc) * FixedPointToMm
    );

    if (scene.paperSizeMm.isEmpty())
        throw std::runtime_error(
            "Invalid physical paper dimensions");

            
    // Check physical geometry rather than silently correcting serialized dimensions.
    const auto physicalCanvas = scene.canvasSizeMm();
    const auto expectedCanvas = QSizeF(scene.paperSizeMm.width()-scene.marginsMm.left()-scene.marginsMm.right(),
                                       scene.paperSizeMm.height()-scene.marginsMm.top()-scene.marginsMm.bottom());
    if (std::abs(physicalCanvas.width()-expectedCanvas.width()) > 0.05 ||
        std::abs(physicalCanvas.height()-expectedCanvas.height()) > 0.05)
        scene.warnings << "Paper, margins and canvas dimensions disagree";

    // Resolve the scene table.

    const auto sceneId =
        pageReader.u32(0x12);

    const auto &table = requireRecord(
        document,
        sceneId,
        0x04
    );

    // Children in the observed group records have absolute page-space
    // bounds and already include the group's rotation. Flatten in stored
    // order; do not apply the parent transform a second time.
    auto decodeTable = [&](auto &&self, QByteArrayView data, qsizetype base,
                           int depth, bool requireTerminator) -> qsizetype {
        if (depth > 32) throw std::runtime_error("Group nesting limit exceeded");
        BinaryReader reader(data);
        qsizetype cursor = 0;
        while (cursor < reader.size()) {
            const auto type = reader.u16(cursor);
            const auto length = reader.u32(cursor+2);
            const auto raw = reader.bytes(cursor, 6+qsizetype(length));
            const auto offset = base+cursor;
            cursor += raw.size();
            if (type == 0) {
                if (length != 0) throw std::runtime_error("Invalid scene terminator");
                return cursor;
            }
            if (type == 0x0fa0 || type == 0x0fa1) continue;
            if (type == 0x0005) {
                // Observed group child table starts at +0xf0 and includes
                // its own non-artwork entries and optional terminator.
                if (raw.size() < 0xf0) throw std::runtime_error("Truncated group");
                self(self,raw.sliced(0xf0),offset+0xf0,depth+1,false);
                scene.warnings << "Group layout is provisional";
                continue;
            }
            if (type != quint16(PmwObjectType::Text) &&
                type != quint16(PmwObjectType::Graphic) &&
                type != quint16(PmwObjectType::Line)) {
                scene.unhandledTypes.append(type);
                continue;
            }
            BinaryReader objectReader(raw);
            PmwSceneObject object;
            object.type = static_cast<PmwObjectType>(type);
            object.sceneOffset = offset;
            object.groupDepth = depth;
            object.rawData = QByteArray(raw.data(),raw.size());
            object.rotationRadians = objectReader.f64(0x08);
            if (!std::isfinite(object.rotationRadians))
                throw std::runtime_error("Invalid object rotation");
            object.transformedBounds = readBounds(objectReader,0xa8);
            object.bounds = readBounds(objectReader,0xb8);
            if (object.type == PmwObjectType::Line) {
                // Only one diagonal line fixture; endpoint direction and
                // stroke semantics remain provisional.
                object.vectorPath.moveTo(object.bounds.topLeft());
                object.vectorPath.lineTo(object.bounds.bottomRight());
                object.vectorStroke = QPen(Qt::black, 1.0);
                scene.warnings << "Line direction and stroke are provisional";
            } else {
                object.recordId = objectReader.u32(0xe0);
                if (object.type == PmwObjectType::Text) {
                    decodeText(document,object);
                    if (object.textWarpId)
                        scene.warnings << QString("Text deformation is provisional: %1 (record %2)")
                            .arg(object.textWarpName).arg(object.textWarpId);
                    if (object.textScaleY != 1.0)
                        scene.warnings << "Fitted text scaling is provisional";
                    for (const auto &span : object.textSpans) {
                        if (span.style.outline) {
                            scene.warnings << "Text outline color and width are provisional";
                            break;
                        }
                    }
                }
                else {
                    decodeGraphic(document,object);
                    if (!object.headlineFont.isEmpty())
                        scene.warnings << "Headline effects and glyph geometry are provisional";
                    if (object.image.isNull() && object.metafilePrimitives.isEmpty() && object.vectorPath.isEmpty() && object.headlineText.isEmpty())
                        scene.warnings << QString("Unsupported graphic record %1").arg(object.recordId);
                    if (!object.graphicDecodeWarning.isEmpty()) scene.warnings << object.graphicDecodeWarning;
                    if (object.isMetafile) scene.warnings << "WMF polygon mapping, strokes and PMW crop/transform semantics are provisional";
                    if (object.headlineWarpKind != 0)
                        scene.warnings << (object.headlineWarpKind==2 && (object.headlineWarpPreset==59 || object.headlineWarpPreset==32 || object.headlineWarpPreset==33)
                            ? QString("Headline warp preset %1 uses approximate centered taper").arg(object.headlineWarpPreset)
                            : QString("Headline warp preset %1 is not rendered").arg(object.headlineWarpPreset));
                    if (object.headlineEffectKind!=0)
                        scene.warnings << "Headline secondary effect rendering and displacement are provisional";
                    if (!object.headlineGradientStops.isEmpty()) scene.warnings << "Headline gradient mapping and extent are provisional";
                    if (!object.image.isNull()) scene.warnings << "Raster crop/transform semantics are provisional";
                    if (objectReader.u32(0x60) != 0)
                        scene.warnings << "Object effects (including shadows) may not be rendered";
                    if (object.vectorStrokeWidthRaw || object.vectorStrokeKind)
                        scene.warnings << "Vector stroke widths are provisional";
                    if (object.vectorFillKind == 2)
                        scene.warnings << "Gradient direction/interpolation is provisional";
                }
            }
            scene.objects.append(std::move(object));
        }
        if (requireTerminator) throw std::runtime_error("Missing scene terminator");
        return cursor;
    };
    const auto consumed = decodeTable(decodeTable,QByteArrayView(table.payload),0,0,true);
    scene.trailingData = table.payload.mid(consumed);

    return scene;
}

}
