#include <avryj-printshop/artwork.h>
#include <avryj-printshop/pmwreader.h>
#include <QFile>
#include <QBuffer>
#include <QImageIOHandler>
#include <algorithm>
#include <QFileInfo>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QSaveFile>
#include <QtEndian>
#include <cmath>
#include <stdexcept>

namespace avryj_printshop {
namespace {
void require(bool yes, const char *message) { if (!yes) throw std::runtime_error(message); }
bool validSize(QSizeF mm) { return std::isfinite(mm.width()) && std::isfinite(mm.height()) && mm.width()>0 && mm.height()>0 && mm.width()<=5000 && mm.height()<=5000; }
// Do not confuse Qt's default screen density with explicitly stored PNG pHYs.
QSize pngDensity(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.read(8)!=QByteArray::fromHex("89504e470d0a1a0a")) return {};
    for (int i=0;i<4096 && !f.atEnd();++i) {
        const auto header=f.read(8);
        if (header.size()!=8) break;
        const auto n=qFromBigEndian<quint32>(header.constData());
        const auto kind=header.mid(4);
        if (kind=="IDAT" || kind=="IEND") break;
        if (qint64(n)+4>f.size()-f.pos()) break;
        if (kind=="pHYs" && n==9) {
            const auto data=f.read(9);
            if (data.size()!=9 || data.at(8)!=1) return {};
            const auto x=qFromBigEndian<quint32>(data.constData()), y=qFromBigEndian<quint32>(data.constData()+4);
            if (x && y && x<=10000000 && y<=10000000) return QSize(int(x),int(y));
            return {};
        }
        if (!f.seek(f.pos()+qint64(n)+4)) break;
    }
    return {};
}
// Baseline TIFF IFD0 is also used in JPEG EXIF. Only absolute resolution
// with both rational values and an explicit physical unit is accepted.
QSize tiffDensity(QIODevice &device) {
    auto read=[&](qint64 offset,qint64 length)->QByteArray {
        if(offset<0||length<0||offset>device.size()||length>device.size()-offset||!device.seek(offset))return {};
        return device.read(length);
    };
    const auto header=read(0,8);if(header.size()!=8)return {};
    const bool le=header.left(2)=="II";if(!le&&header.left(2)!="MM")return {};
    auto u16=[le](const char *p){return le?qFromLittleEndian<quint16>(p):qFromBigEndian<quint16>(p);};
    auto u32=[le](const char *p){return le?qFromLittleEndian<quint32>(p):qFromBigEndian<quint32>(p);};
    if(u16(header.constData()+2)!=42)return {}; // BigTIFF not handled here.
    const auto offset=u32(header.constData()+4);const auto countBytes=read(offset,2);if(countBytes.size()!=2)return {};
    const auto count=u16(countBytes.constData());if(count>4096)return {};
    const auto entries=read(qint64(offset)+2,qint64(count)*12);if(entries.size()!=qint64(count)*12)return {};
    double x=0,y=0;int unit=0;bool seenX=false,seenY=false,seenUnit=false;
    for(int i=0;i<count;++i){const auto *p=entries.constData()+i*12;const auto tag=u16(p),type=u16(p+2);const auto n=u32(p+4);
        if(tag==282||tag==283){bool &seen=tag==282?seenX:seenY;if(seen||type!=5||n!=1)return {};seen=true;
            const auto ratio=read(u32(p+8),8);if(ratio.size()!=8||!u32(ratio.constData()+4))return {};
            (tag==282?x:y)=double(u32(ratio.constData()))/u32(ratio.constData()+4);
        }else if(tag==296){if(seenUnit||type!=3||n!=1)return {};seenUnit=true;unit=u16(p+8);}
    }
    const double factor=unit==2?1000.0/25.4:unit==3?100.0:0;
    x*=factor;y*=factor;
    if(x<1||y<1||x>10000000||y>10000000)return {};
    return {qRound(x),qRound(y)};
}
QSize jpegDensity(const QString &path) {
    QFile f(path);if(!f.open(QIODevice::ReadOnly)||f.read(2)!=QByteArray::fromHex("ffd8"))return {};
    QSize density;bool conflict=false;
    auto accept=[&](QSize d){if(d.isEmpty())return;if(!density.isEmpty()&&(std::abs(d.width()-density.width())>std::max(2.0,density.width()*0.01)||std::abs(d.height()-density.height())>std::max(2.0,density.height()*0.01)))conflict=true;else if(density.isEmpty())density=d;};
    for(int i=0;i<4096&&!f.atEnd();++i){
        if(f.read(1)!=QByteArray(1,char(0xff)))break;
        QByteArray marker=f.read(1);while(marker==QByteArray(1,char(0xff)))marker=f.read(1);
        if(marker.size()!=1)break;const auto m=quint8(marker.at(0));if(m==0xda||m==0xd9)break;
        if(m==0x01||(m>=0xd0&&m<=0xd7))continue;
        const auto length=f.read(2);if(length.size()!=2)break;const auto n=qFromBigEndian<quint16>(length.constData());if(n<2||n-2>f.size()-f.pos())break;
        if(m==0xe0||m==0xe1){const auto data=f.read(n-2);if(data.size()!=n-2)break;
            if(m==0xe0&&data.size()>=12&&data.startsWith(QByteArray("JFIF\0",5))){const auto unit=quint8(data.at(7));const double factor=unit==1?1000.0/25.4:unit==2?100.0:0;
                const double x=qFromBigEndian<quint16>(data.constData()+8)*factor,y=qFromBigEndian<quint16>(data.constData()+10)*factor;
                if(x>=1&&y>=1&&x<=10000000&&y<=10000000)accept({qRound(x),qRound(y)});
            }else if(m==0xe1&&data.startsWith(QByteArray("Exif\0\0",6))){QBuffer exif;exif.setData(data.mid(6));exif.open(QIODevice::ReadOnly);accept(tiffDensity(exif));}
        }else if(!f.seek(f.pos()+n-2))break;
    }
    return conflict?QSize():density;
}
QString label(const QString &ext) {
    if (ext=="png") return "PNG: lossless raster pixels; may store alpha, physical resolution and ICC profiles. No editable layers or vector geometry.";
    if (ext=="jpeg" || ext=="jpg") return "JPEG: lossy photographic raster compression; no transparency or editable layers.";
    return "TIFF: flexible raster container that may store high bit depth, multiple pages and color profiles. This reader supports a single decoded image only.";
}
}
QString Artwork::openFilter() { return "Artwork (*.sig *.png *.jpg *.jpeg *.tif *.tiff);;All files (*)"; }
QStringList Artwork::exportFormats() {
    QStringList formats{"png"};
    const auto writers=QImageWriter::supportedImageFormats();
    if (writers.contains("jpeg") || writers.contains("jpg")) formats<<"jpg";
    if (writers.contains("tiff") || writers.contains("tif")) formats<<"tiff";
    formats<<"pdf"<<"svg";
    return formats;
}
void Artwork::setPhysicalSize(QSizeF mm) {
    require(isRaster() && validSize(mm),"Invalid raster physical size (maximum 5000 mm per axis)");
    scene.paperSizeMm=mm; scene.pageSize=mm/PmwMmPerUnit; scene.marginsMm={};
    scene.landscape=mm.width()>mm.height();
    PmwSceneObject obj;
    obj.bounds=QRectF(QPointF(),scene.pageSize); obj.transformedBounds=obj.bounds; obj.image=pixels;
    scene.objects={obj};
}
Artwork Artwork::load(const QString &path) {
    Artwork a; a.path=QFileInfo(path).absoluteFilePath();
    const auto ext=QFileInfo(path).suffix().toLower();
    if (ext=="sig") {
        a.format="sig"; a.explanation="SIG: legacy Print Shop document with text, drawing instructions, embedded raster images and vector clipart. Rendering is reverse-engineered; editing round-trips are not supported.";
        a.scene=PmwSceneReader::read(PmwReader::read(path)); a.sizeFromMetadata=true; return a;
    }
    QImageReader reader(path); reader.setAutoTransform(true);reader.setDecideFormatFromContent(true);
    const auto codec=reader.format().toLower();
    require(codec=="png" || codec=="jpeg" || codec=="jpg" || codec=="tiff" || codec=="tif", "Unsupported input format or missing image codec");
    // Don't silently discard pages or frames. Unknown TIFF page count is also rejected.
    require((codec=="tiff" || codec=="tif") ? reader.imageCount()==1 : !reader.supportsAnimation(), "Multipage/animated input is not supported yet");
    const auto sz=reader.size();
    require(sz.isValid() && !sz.isEmpty() && qint64(sz.width())*sz.height()<=64LL*1024*1024,"Raster input exceeds 64 megapixel limit or has unknown dimensions");
    const auto transformation=reader.transformation();
    a.pixels=reader.read();
    if (a.pixels.isNull()) throw std::runtime_error(reader.errorString().toStdString());
    require(a.pixels.sizeInBytes()<=512LL*1024*1024,"Decoded image exceeds 512 MiB limit");
    a.format=QString::fromLatin1(codec); a.explanation=label(a.format);
    QSize density;
    if(codec=="png")density=pngDensity(path);
    else if(codec=="jpeg"||codec=="jpg")density=jpegDensity(path);
    else {QFile file(path);if(file.open(QIODevice::ReadOnly))density=tiffDensity(file);}
    // Qt autoTransform rotates/mirrors the pixel array; quarter turns swap axes.
    if(transformation.testFlag(QImageIOHandler::TransformationRotate90))density.transpose();
    if (density.isValid() && !density.isEmpty()) {
        const QSizeF mm(a.pixels.width()*1000.0/density.width(),a.pixels.height()*1000.0/density.height());
        if (validSize(mm)) { a.setPhysicalSize(mm); a.sizeFromMetadata=true; }
    }
    if (!a.sizeFromMetadata) {
        // A suggested size only; the desktop requires explicit acceptance.
        const int dx=a.pixels.dotsPerMeterX(),dy=a.pixels.dotsPerMeterY();
        QSizeF mm(a.pixels.width()*1000.0/(dx>0?dx:11811),a.pixels.height()*1000.0/(dy>0?dy:11811));
        if (!validSize(mm)) mm=QSizeF(a.pixels.size())*(25.4/300.0);
        a.setPhysicalSize(mm);
    }
    return a;
}
QStringList Artwork::conversionNotes(const QString &format) const {
    QStringList n;
    const bool raster=format=="png" || format=="jpg" || format=="tiff";
    if (!isRaster()) {
        n << "Original Print Shop editing structure and private settings are not retained.";
        if (raster) n << "Text, shapes and vector clipart become pixels at the selected resolution.";
        else n << "Supported drawing operations remain vector where the Qt backend permits; embedded rasters remain pixels.";
        n << Output::warnings(scene);
    } else {
        if (!sizeFromMetadata) n << "Physical size was supplied or confirmed manually; original density was not independently verified.";
        if (!raster) n << "Raster content stays raster. The paper background is white; ICC embedding is not guaranteed by this backend.";
        else n << "No resampling when Keep source pixel dimensions is selected. Compression or color conversion may still change samples. Other metadata (e.g. EXIF) is not guaranteed.";
        if (!pixels.colorSpace().isValid()) n << "No valid decoded color profile; no profile conversion is performed.";
        if (pixels.hasAlphaChannel() && (format=="jpg" || !raster)) n << "Transparency will be composited on white.";
    }
    if (format=="jpg") n << "JPEG uses lossy compression and may reduce bit depth.";
    if (format=="tiff") n << "Single-image TIFF only; encoder may change bit depth or metadata.";
    return n;
}
QSize exportPixelSize(const Artwork &a,const ArtworkExport &o) {
    require(validSize(o.sizeMm) && o.dpi>=1 && o.dpi<=9600,"Invalid export dimensions or DPI");
    if (a.isRaster() && o.keepPixels) return a.pixels.size();
    const auto w=std::round(o.sizeMm.width()*o.dpi/25.4),h=std::round(o.sizeMm.height()*o.dpi/25.4);
    require(w>=1 && h>=1 && w<=100000 && h<=100000 && w*h<=64.0*1024*1024,"Export exceeds 64 megapixel limit");
    return QSize(int(w),int(h));
}
void exportArtwork(const QString &path,const Artwork &a,const ArtworkExport &o) {
    require(validSize(o.sizeMm) && o.dpi>=1 && o.dpi<=9600,"Invalid export dimensions or DPI");
    const auto ext=QFileInfo(path).suffix().toLower();
    require(ext=="png" || ext=="jpg" || ext=="jpeg" || ext=="tiff" || ext=="tif" || ext=="pdf" || ext=="svg", "Unsupported output format");
    if (!a.path.isEmpty()) {
        const QFileInfo source(a.path), dest(path);
        require(source.absoluteFilePath()!=dest.absoluteFilePath() && (dest.canonicalFilePath().isEmpty() || source.canonicalFilePath()!=dest.canonicalFilePath()),"Cannot overwrite original artwork");
    }
    if (!o.allowApproximate) require(Output::warnings(a.scene).isEmpty(),"Approximate rendering has not been approved");
    if (o.assignSource.isValid() || o.convertTo.isValid())
        require(a.isRaster() && ext!="pdf" && ext!="svg","Profile operations currently support raster-to-raster export only");
    if (ext=="pdf" || ext=="svg") {
        OutputOptions opts; opts.area=o.area; opts.dpi=o.dpi; opts.allowApproximate=o.allowApproximate; opts.targetSizeMm=o.sizeMm;
        Output::save(path,a.scene,opts); return;
    }
    const auto sz=exportPixelSize(a,o);
    QImage result;
    if (a.isRaster()) {
        result=a.pixels.size()==sz ? a.pixels : a.pixels.scaled(sz,Qt::IgnoreAspectRatio,o.smooth?Qt::SmoothTransformation:Qt::FastTransformation);
    } else {
        OutputOptions opts; opts.area=o.area; opts.dpi=o.dpi; opts.targetSizeMm=o.sizeMm; opts.allowApproximate=o.allowApproximate;
        result=Output::raster(a.scene,opts);
    }
    require(!result.isNull(),"Cannot allocate raster export");
    if (a.isRaster()) result.setColorSpace(a.pixels.colorSpace());
    if (o.assignSource.isValid()) result.setColorSpace(o.assignSource);
    if (o.convertTo.isValid()) {
        require(result.colorSpace().isValid(),"Choose an explicit source profile before converting untagged RGB");
        result=result.convertedToColorSpace(o.convertTo);
        require(!result.isNull() && result.colorSpace().isValid(),"Color conversion failed");
    }
    if (ext=="jpg" || ext=="jpeg") {
        if (result.hasAlphaChannel()) {
            QImage flat(result.size(),QImage::Format_RGB32); require(!flat.isNull(),"Cannot allocate JPEG background");
            flat.setColorSpace(result.colorSpace()); flat.fill(Qt::white); QPainter p(&flat); p.drawImage(0,0,result); p.end(); result=flat;
        }
    }
    const double dx=sz.width()*1000.0/o.sizeMm.width(), dy=sz.height()*1000.0/o.sizeMm.height();
    require(dx>=1 && dy>=1 && dx<=10000000 && dy<=10000000,"Resulting pixel density is outside the supported metadata range");
    result.setDotsPerMeterX(qRound(dx));
    result.setDotsPerMeterY(qRound(dy));
    QSaveFile file(path); if (!file.open(QIODevice::WriteOnly)) throw std::runtime_error(file.errorString().toStdString());
    QImageWriter writer(&file,(ext=="jpg" || ext=="jpeg")?QByteArray("jpeg"):(ext=="tif" || ext=="tiff")?QByteArray("tiff"):QByteArray("png"));
    if (ext=="jpg" || ext=="jpeg") writer.setQuality(o.jpegQuality);
    if (!writer.write(result)) throw std::runtime_error(writer.errorString().toStdString());
    if (!file.commit()) throw std::runtime_error(file.errorString().toStdString());
}
}
