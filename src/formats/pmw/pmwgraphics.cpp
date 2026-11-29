#include "pmwdecode_p.h"
#include "pmwimage.h"
#include "pmwpath.h"
#include "pmwwmf.h"
#include <bit>
#include <cmath>

namespace avryj_printshop::pmw_detail {

// The Head section has variable font and effect data. Decode the
// text suffix and known solid fill; preserve unsupported effects.
static void decodeHeadline(const QByteArray &payload, PmwSceneObject &object)
{
    const BinaryReader r(payload);
    if (payload.size() < 128) return;
    const qsizetype dir = payload.size() - 128;
    if (payload.mid(dir+64, 4) != "daeH") return;
    const qsizetype start = 0x78 + qsizetype(r.u32(dir+76));
    const qsizetype length = r.u32(dir+80);
    if (start > dir || length > dir-start || length < 0x40) return;
    const BinaryReader head(r.bytes(start,length));
    const auto fontLength = head.u32(0x38);
    if (fontLength == 0 || fontLength > 256) return;
    const auto font = head.bytes(0x3c,fontLength);
    if (font[font.size()-1] != '\0') return;
    object.headlineFont = QString::fromLatin1(font.data(),font.size()-1);
    const qsizetype end = 0x3c+fontLength;
    // The observed text suffix follows a 0xffff marker and length,
    // with 40-43 bytes of trailing metadata/alignment. Scan only this
    // bounded suffix, rejecting ambiguous candidates.
    qsizetype textStart = -1, textLength = 0;
    for (qsizetype o = qMax(end, length-4096); o+8 < length; ++o) {
        if (head.u32(o) != 0x0000ffff) continue;
        const auto n = head.u32(o+4);
        if (!n || n > quint32(length-o-8)) continue;
        const auto trailing = length-o-8-n;
        if (trailing < 40 || trailing > 43) continue;
        const auto text = head.bytes(o+8,n);
        if (text[text.size()-1] != '\0') continue;
        if (QByteArray(text.data(),text.size()-1).contains('\0')) continue;
        if (textStart >= 0) return;
        textStart = o+8;
        textLength = n-1;
    }
    if (textStart < 0) return;
    const auto text = head.bytes(textStart,textLength);
    object.headlineText = QString::fromLatin1(text.data(),text.size());
    if (length-end >= 0x4a) {
        object.headlineWeightRaw = head.u16(end+2);
        object.headlineSlantRaw = head.u16(end+4);
        object.headlineWarpKind = head.u16(end+0x26);
        object.headlineWarpPreset = head.u16(end+0x28);
        object.headlineWarpEnabled = head.u16(end+0x36) != 0;
        qsizetype strokeOffset = -1;
        const auto fillKind = head.u32(end+0x40);
        if (fillKind == 1) {
            object.headlineColor = QColor::fromRgba64(head.u16(end+0x44),head.u16(end+0x46),head.u16(end+0x48),65535);
            strokeOffset = end+0x4a;
        } else if (fillKind == 2 && textStart-end >= 0x94) {
            // Observed linear multistop fill structure, same 14-byte
            // stop encoding as Path gradients. Other gradient types
            // and their transform/angle fields remain unverified.
            const double angle = std::bit_cast<float>(head.u32(end+0x4e));
            if (std::isfinite(angle) && std::abs(angle) <= 100.0)
                object.headlineGradientAngle = angle;
            // Adjacent unaligned float predicts the measured artist fill
            // extent after the observed 1.25 VIEW-to-scene unit conversion.
            const double span = std::bit_cast<float>(head.u32(end+0x52));
            if (std::isfinite(span) && span > 0.0)
                object.headlineGradientSpanRaw = span;
            const auto count = head.u32(end+0x90);
            if (count > 0 && count <= 256 &&
                qsizetype(count)*14 <= textStart-end-0x94) {
                QGradientStops stops;
                for (quint32 i=0;i<count;++i) {
                    const qsizetype o=end+0x94+14*qsizetype(i);
                    const auto position=std::bit_cast<float>(head.u32(o+10));
                    if (!std::isfinite(position) || position<0 || position>1) {
                        stops.clear(); break;
                    }
                    stops.append({position,QColor::fromRgba64(head.u16(o),head.u16(o+2),head.u16(o+4),65535)});
                }
                object.headlineGradientStops=stops;
                if (!stops.isEmpty()) strokeOffset = end+0x94+14*qsizetype(count);
            }
        }
        // Candidate stroke block immediately after the fill (solid or
        // observed multistop gradient). The physical width is unresolved.
        if (strokeOffset >= 0 && strokeOffset <= textStart-10) {
            object.headlineStrokeKind = head.u16(strokeOffset);
            object.headlineStrokeWidthRaw = head.u16(strokeOffset+2);
            object.headlineStrokeColor = QColor::fromRgba64(
                head.u16(strokeOffset+4), head.u16(strokeOffset+6),
                head.u16(strokeOffset+8), 65535);

            // A 36-byte stroke block is followed by a second fill and
            // an effect block. The observed multistop form is identical
            // to the primary fill encoding. Only render observed mode 5.
            const qsizetype secondary = strokeOffset+36;
            qsizetype effect = -1;
            if (secondary <= textStart-10) {
                const auto kind=head.u32(secondary);
                if (kind==1) {
                    object.headlineEffectColor=QColor::fromRgba64(
                        head.u16(secondary+4),head.u16(secondary+6),
                        head.u16(secondary+8),65535);
                    effect=secondary+10;
                } else if (kind==2 && secondary<=textStart-0x54) {
                    const auto count=head.u32(secondary+0x50);
                    if (count>0 && count<=256 &&
                        qsizetype(count)*14<=textStart-secondary-0x54) {
                        QGradientStops stops;
                        for (quint32 i=0;i<count;++i) {
                            const auto o=secondary+0x54+14*qsizetype(i);
                            const auto pos=std::bit_cast<float>(head.u32(o+10));
                            if (!std::isfinite(pos) || pos<0 || pos>1 ||
                                (!stops.isEmpty() && pos<stops.last().first)) {
                                stops.clear(); break;
                            }
                            stops.append({pos,QColor::fromRgba64(head.u16(o),
                                head.u16(o+2),head.u16(o+4),65535)});
                        }
                        if (!stops.isEmpty()) {
                            object.headlineEffectStops=stops;
                            effect=secondary+0x54+14*qsizetype(count);
                        }
                    }
                }
            }
            if (effect>=0 && effect<=textStart-8) {
                object.headlineEffectKind=head.u16(effect);
                object.headlineEffectMode=head.u16(effect+2);
                object.headlineEffectXRaw=std::bit_cast<qint16>(head.u16(effect+4));
                object.headlineEffectYRaw=std::bit_cast<qint16>(head.u16(effect+6));
                if (effect<=textStart-16) {
                    const double scalar=head.f64(effect+8);
                    if (std::isfinite(scalar) && scalar>0 && scalar<=1)
                        object.headlineEffectScalar=scalar;
                }
            }
        }
    }
}

void decodeGraphic(
    const PmwDocument &document,
    PmwSceneObject &object)
{
    const auto &graphic = requireRecord(
        document,
        object.recordId,
        0x22
    );

    if (graphic.payload.mid(0x7c, 5) ==
        QByteArray("Path\0", 5))
    {
        const auto decoded = PmwPath::decode(
            graphic.payload,
            object.bounds
        );

        object.vectorPath = decoded.path;
        object.vectorFill = decoded.fill;
        object.vectorBrush = decoded.brush;
        object.vectorStroke = decoded.stroke;

        object.vectorFillKind =
            decoded.fillKind;

        object.vectorStrokeKind =
            decoded.strokeKind;

        object.vectorStrokeWidthRaw =
            decoded.strokeWidthRaw;

        object.vectorAppearanceSupported =
            decoded.appearanceSupported;

        return;
    }

    if (graphic.payload.mid(0x7c, 9) == QByteArray("Headline\0",9)) {
        decodeHeadline(graphic.payload, object);
        return;
    }
    // Other graphic subtypes remain unsupported.

    if (graphic.payload.size() < 0x80)
        return;

    if (graphic.payload.mid(0x78, 4) != "DIPL")
        return;

    BinaryReader graphicReader(graphic.payload);

    object.imageMetadataId =
        graphicReader.u32(0x7c);

    const auto &metadata = requireRecord(
        document,
        object.imageMetadataId,
        0x05
    );

    BinaryReader metadataReader(metadata.payload);

    object.imageDataId =
        metadataReader.u32(0x06);

    const auto &imageData = requireRecord(
        document,
        object.imageDataId,
        0x0b
    );

    object.embeddedImageData = PmwImage::extract(imageData);
    object.isMetafile = object.embeddedImageData.startsWith(QByteArray::fromHex("d7cdc69a"));
    if (object.isMetafile) {
        try {
            object.metafilePrimitives = decodeWmf(object.embeddedImageData, object.bounds);
        } catch (const std::exception &e) {
            object.graphicDecodeWarning = QString("WMF record %1: %2").arg(object.recordId).arg(QString::fromUtf8(e.what()));
        }
    } else {
        object.image = QImage::fromData(object.embeddedImageData);
        if (object.image.isNull())
            object.graphicDecodeWarning = QString("Cannot decode embedded image record %1").arg(object.imageDataId);
    }
    // Locate the DIPL transform section by its directory tag. The
    // determinant distinguishes reflected from ordinary transforms even
    // when rotation is also present. Reflection axis is provisional.
    const auto &payload = graphic.payload;
    constexpr qsizetype directorySize = 8*32;
    if (payload.size() >= directorySize) {
        const auto dir = payload.size()-directorySize;
        for (qsizetype e = dir; e < payload.size(); e += 32) {
            if (payload.mid(e,4) != QByteArray("WEIV",4)) continue;
            const qsizetype start = 0x78+qsizetype(graphicReader.u32(e+12));
            const qsizetype length = graphicReader.u32(e+16);
            if (start > dir || length > dir-start || length < 0x3e8) break;
            const BinaryReader transform(graphicReader.bytes(start,length));
            // Matrix starts at section +0x3d8 (observed DIPL versions).
            const auto f = [&](qsizetype o) { return double(std::bit_cast<float>(transform.u32(o))); };
            const double det = f(0x3d8)*f(0x3e4)-f(0x3dc)*f(0x3e0);
            object.imageMirrorX = std::isfinite(det) && det < -0.5;
            break;
        }
    }
}

} // namespace avryj_printshop::pmw_detail
