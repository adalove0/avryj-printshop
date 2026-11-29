#pragma once
#include <avryj-printshop/artwork.h>
#include <QCheckBox>
#include <QKeyEvent>
#include <QGridLayout>
#include <QHash>
#include <QDateTime>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QPixmap>
#include <QPainter>
#include <algorithm>
#include <QScrollArea>
#include <QPushButton>
#include <QSettings>
#include <QSet>
#include <utility>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>
#include <exception>
#include <stdexcept>

namespace desktop {
using namespace avryj_printshop;
// Enter in a numeric field may commit an edit, but must never dispatch a job.
class NoReturnOnButton : public QObject {
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *obj,QEvent *event) override {
        if(event->type()==QEvent::KeyPress){const auto *key=static_cast<QKeyEvent *>(event);if(key->key()==Qt::Key_Return||key->key()==Qt::Key_Enter){event->accept();return true;}}
        return QObject::eventFilter(obj,event);
    }
};
inline void disableDialogDefaults(QDialog *dialog) {
    auto *filter=new NoReturnOnButton(dialog);
    for(auto *button:dialog->findChildren<QPushButton *>()){button->setAutoDefault(false);button->setDefault(false);button->installEventFilter(filter);}
}
inline QString pathRow(QLineEdit *field,QWidget *parent,QFormLayout *form,const QString &label) {
    auto *row=new QWidget(parent); auto *h=new QHBoxLayout(row); h->setContentsMargins(0,0,0,0);
    field->setMinimumWidth(0); h->addWidget(field,1); auto *browse=new QPushButton("Browse…",row); h->addWidget(browse);
    QObject::connect(browse,&QPushButton::clicked,row,[field,row]{const auto p=QFileDialog::getExistingDirectory(row,"Choose directory",field->text()); if(!p.isEmpty()) field->setText(p);});
    form->addRow(label,row); return field->text();
}
inline QStringList availableUnits() {QStringList units{"in","mm"};if(QSettings().value("display/showCm",false).toBool())units<<"cm";return units;}
inline QString unitPreference() { const auto unit=QSettings().value("display/unit","in").toString();return availableUnits().contains(unit)?unit:QString("in"); }
inline double mmPerUnit(const QString &unit) {return unit=="mm"?1.0:unit=="cm"?10.0:25.4;}
inline QColorSpace namedProfile(int i) {switch(i){case 1:return QColorSpace(QColorSpace::SRgb);case 2:return QColorSpace(QColorSpace::AdobeRgb);case 3:return QColorSpace(QColorSpace::ProPhotoRgb);default:return {};}}
inline QString sizeText(QSizeF mm,const QString &unit) {
    return QString("%1 × %2 %3").arg(mm.width()/mmPerUnit(unit),0,'f',3).arg(mm.height()/mmPerUnit(unit),0,'f',3).arg(unit);
}
inline QDoubleSpinBox *dimension(QWidget *parent,const QString &unit) {
    auto *s=new QDoubleSpinBox(parent); const auto u=mmPerUnit(unit);
    s->setDecimals(6); s->setRange(0.001/u,5000/u); s->setSuffix(" "+unit); return s;
}
inline bool confirmSize(Artwork &a,QWidget *parent) {
    if (!a.isRaster() || a.sizeFromMetadata) return true;
    // Reuse explicitly confirmed dimensions within this session for unchanged files.
    static QHash<QString,QSizeF> confirmed;
    const QFileInfo info(a.path);
    const auto key=info.absoluteFilePath()+"|"+QString::number(info.size())+"|"+QString::number(info.lastModified().toMSecsSinceEpoch());
    if(!a.path.isEmpty()&&confirmed.contains(key)){a.setPhysicalSize(confirmed.value(key));return true;}
    QDialog d(parent); d.setWindowTitle("Confirm artwork size"); auto *l=new QVBoxLayout(&d);
    auto *msg=new QLabel("This image has missing, ambiguous or unsupported physical resolution metadata. Confirm its intended size before printing or exporting. The initial values are suggestions from the decoder, not measured dimensions.",&d);
    msg->setText(QFileInfo(a.path).fileName()+"\n\n"+msg->text());msg->setTextFormat(Qt::PlainText);msg->setWordWrap(true); l->addWidget(msg);
    const auto unit=unitPreference(); const auto u=mmPerUnit(unit);
    auto *f=new QFormLayout; auto *w=dimension(&d,unit); auto *h=dimension(&d,unit);
    w->setValue(a.scene.paperSizeMm.width()/u); h->setValue(a.scene.paperSizeMm.height()/u);
    f->addRow("Width",w); f->addRow("Height",h); l->addLayout(f);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&d); l->addWidget(buttons);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept); QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    if(d.exec()!=QDialog::Accepted) return false;
    a.setPhysicalSize(QSizeF(w->value()*u,h->value()*u));
    if(!a.path.isEmpty()){if(confirmed.size()>=256)confirmed.clear();confirmed.insert(key,a.scene.paperSizeMm);}return true;
}
inline int memoryWarning() {return QSettings().value("export/warnMiB",128).toInt();}
inline bool approveMemory(QWidget *parent,QSize sz) {
    // Use worst-case decoded 64-bit pixels as a conservative buffer estimate.
    const double mib=double(sz.width())*sz.height()*8/(1024*1024);
    return mib<=memoryWarning() || QMessageBox::warning(parent,"Large export",QString("One uncompressed pixel buffer could occupy %1 MiB. Encoded file size is not predictable; temporary buffers may require more memory. Continue?").arg(mib,0,'f',1),QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Yes;
}
inline void showPreferences(QWidget *parent) {
    QDialog d(parent); d.setWindowTitle("Avryj Printshop preferences"); auto *l=new QFormLayout(&d);
    auto *unit=new QComboBox(&d); unit->addItems(availableUnits()); unit->setCurrentText(unitPreference()); l->addRow("Default physical unit",unit);
    auto *cm=new QCheckBox("Offer centimeters (optional)",&d);cm->setChecked(availableUnits().contains("cm"));l->addRow(cm);
    QObject::connect(cm,&QCheckBox::toggled,&d,[unit](bool on){const auto before=unit->currentText();unit->clear();unit->addItems({"in","mm"});if(on)unit->addItem("cm");if(unit->findText(before)>=0)unit->setCurrentText(before);});
    auto *memory=new QSpinBox(&d); memory->setRange(1,512); memory->setSuffix(" MiB"); memory->setValue(memoryWarning()); l->addRow("Large raster buffer warning",memory);
    auto *note=new QLabel("Inches and millimeters are the defaults. Pixel counts are shown for raster files independently of physical units. The warning is overridable; decoder and allocation safety limits are separate. Encoded file size varies with content.",&d); note->setWordWrap(true); l->addRow(note);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&d); l->addRow(buttons);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&d,&QDialog::accept); QObject::connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);
    if(d.exec()==QDialog::Accepted) { QSettings s; s.setValue("display/showCm",cm->isChecked()); s.setValue("display/unit",unit->currentText()); s.setValue("export/warnMiB",memory->value()); }
}
inline void showBatchDialog(const QString &source,const QString &destination,const QString &initialFile,const QString &format,int dpi,bool keep,QWidget *parent);
// A bounded, live artwork preview. Geometry matches the selected export area
// and physical size; it is not an encoded-file or full-resolution proof.
class ExportArtworkPreview : public QWidget {
public:
    explicit ExportArtworkPreview(const Artwork &art,QWidget *parent):QWidget(parent),a(art) {
        setMinimumSize(280,300);setObjectName("exportArtworkPreview");
    }
    void configure(const ArtworkExport &options,const QString &format) {
        o=options;target=format;update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.fillRect(rect(),QColor(65,65,70));
        if(o.sizeMm.isEmpty())return;
        const double scale=std::min((width()-36.0)/o.sizeMm.width(),(height()-36.0)/o.sizeMm.height());
        if(scale<=0)return;
        const QSizeF extent=o.sizeMm*scale;
        const QRectF dest(QPointF((width()-extent.width())/2,(height()-extent.height())/2),extent);
        const auto source=Output::sizeMm(a.scene,o.area);
        if(source.isEmpty())return;
        p.save();p.setClipRect(dest);p.translate(dest.topLeft());
        if(a.isRaster()) {
            const bool raster=target!="pdf"&&target!="svg";
            const bool alpha=raster&&target!="jpg"&&a.pixels.hasAlphaChannel();
            p.fillRect(QRectF(QPointF(),extent),Qt::white);
            if(alpha){constexpr int cell=12;for(int y=0;y<extent.height();y+=cell)for(int x=0;x<extent.width();x+=cell)if((x/cell+y/cell)%2)p.fillRect(QRectF(x,y,cell,cell),QColor(210,210,210));}
            // Sample a bounded thumbnail, never allocate a full-resolution export
            // simply to show a preview. Color transforms use the chosen source and
            // output space, then return to sRGB for display.
            auto thumb=a.pixels.scaled(QSize(1000,1000),Qt::KeepAspectRatio,o.smooth?Qt::SmoothTransformation:Qt::FastTransformation);
            if(o.assignSource.isValid())thumb.setColorSpace(o.assignSource);
            if(o.convertTo.isValid()&&thumb.colorSpace().isValid())thumb=thumb.convertedToColorSpace(o.convertTo);
            if(thumb.colorSpace().isValid())thumb=thumb.convertedToColorSpace(QColorSpace(QColorSpace::SRgb));
            p.setRenderHint(QPainter::SmoothPixmapTransform,o.smooth);
            p.drawImage(QRectF(QPointF(),extent),thumb);
        } else {
            Output::paint(p,a.scene,o.area,extent.width()/source.width(),extent.height()/source.height());
        }
        p.restore();p.setPen(QColor(170,170,175));p.setBrush(Qt::NoBrush);p.drawRect(dest);
    }
private:
    const Artwork &a;ArtworkExport o;QString target;
};
class ExportDialog : public QDialog {
public:
    ExportDialog(const Artwork &art,QWidget *parent):QDialog(parent),a(art),unit(unitPreference()),u(mmPerUnit(unit)) {
        setWindowTitle("Export artwork"); auto *layout=new QVBoxLayout(this);
        auto *scroll=new QScrollArea(this);scroll->setWidgetResizable(true);auto *fields=new QWidget(scroll);auto *f=new QFormLayout(fields);f->setRowWrapPolicy(QFormLayout::WrapAllRows);f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);scroll->setWidget(fields);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);scroll->setMinimumWidth(385);
        type=new QComboBox(this); type->addItems(Artwork::exportFormats()); f->addRow("Format",type);
        area=new QComboBox(this); area->addItems({"Full paper","Artwork canvas"}); f->addRow("Source area",area); area->setEnabled(!a.isRaster());
        name=new QLineEdit(this);name->setObjectName("exportName"); f->addRow("File name (without extension)",name);
        remember=new QCheckBox("Remember last export directory",this); f->addRow(remember);
        folder=new QLineEdit(this);folder->setObjectName("exportFolder"); pathRow(folder,this,f,"Export directory");
        auto *batch=new QPushButton("Batch conversion…",this);f->addRow(batch);
        connect(batch,&QPushButton::clicked,this,[this]{showBatchDialog(a.path.isEmpty()?QDir::homePath():QFileInfo(a.path).absolutePath(),folder->text(),a.path,type->currentText(),dpi->value(),!a.isRaster()||keep->isChecked(),this);});
        w=dimension(this,unit); h=dimension(this,unit); f->addRow("Physical width",w); f->addRow("Physical height",h);
        locked=new QCheckBox("Lock aspect ratio",this); f->addRow(locked);
        keep=new QCheckBox("Keep source pixel dimensions (no resampling)",this); f->addRow(keep); keep->setVisible(a.isRaster());
        dpi=new QSpinBox(this); dpi->setObjectName("exportDpi");dpi->setRange(1,9600); auto *dpiRow=new QWidget(this); auto *dr=new QGridLayout(dpiRow); dr->setContentsMargins(0,0,0,0); dr->addWidget(dpi,0,0,1,3);
        int preset=0;for(int value:{72,96,150,300,600,1200}) {auto *b=new QPushButton(QString::number(value),dpiRow);b->setMinimumWidth(0);dr->addWidget(b,1+preset/3,preset%3);++preset; connect(b,&QPushButton::clicked,this,[this,value]{keep->setChecked(false);dpi->setValue(value);});}
        f->addRow("Raster DPI / PDF rendering resolution",dpiRow);
        algorithm=new QComboBox(this); algorithm->addItems({"Smooth (Qt interpolation)","Fast (nearest neighbor)"}); f->addRow("Raster resampling",algorithm);
        quality=new QSpinBox(this); quality->setRange(0,100); f->addRow("JPEG quality",quality);
        sourceProfile=new QComboBox(this);sourceProfile->addItems({"Use embedded profile / leave untagged","Assign sRGB","Assign Adobe RGB (1998)","Assign ProPhoto RGB"});f->addRow("Source color interpretation",sourceProfile);
        targetProfile=new QComboBox(this);targetProfile->addItems({"Preserve source interpretation","Convert to sRGB","Convert to Adobe RGB (1998)","Convert to ProPhoto RGB"});f->addRow("Output color space",targetProfile);
        profilePreview=new QPushButton("Preview color conversion…",this);f->addRow(profilePreview);connect(profilePreview,&QPushButton::clicked,this,[this]{showColorPreview();});
        for(auto *combo:fields->findChildren<QComboBox *>()){combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);combo->setMinimumContentsLength(14);}
        for(auto *label:fields->findChildren<QLabel *>())label->setWordWrap(true);
        auto *body=new QHBoxLayout;layout->addLayout(body,1);
        body->addWidget(scroll,1);
        auto *previewPanel=new QVBoxLayout;body->addLayout(previewPanel,1);
        auto *heading=new QLabel("Export preview",this);previewPanel->addWidget(heading);
        artworkPreview=new ExportArtworkPreview(a,this);previewPanel->addWidget(artworkPreview,1);
        auto *previewNote=new QLabel("Live size and aspect preview. Not a full-resolution, encoded-file or printer color proof.",this);previewNote->setWordWrap(true);previewPanel->addWidget(previewNote);
        summary=new QLabel(this); summary->setWordWrap(true); previewPanel->addWidget(summary);
        notes=new QPlainTextEdit(this); notes->setReadOnly(true); notes->setMaximumHeight(150); previewPanel->addWidget(notes);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,this); auto *reset=buttons->addButton("Reset all",QDialogButtonBox::ResetRole); reset->setObjectName("exportReset");go=buttons->addButton("Export",QDialogButtonBox::AcceptRole); layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject); connect(go,&QPushButton::clicked,this,[this]{runExport();}); connect(reset,&QPushButton::clicked,this,[this]{defaults();});
        connect(area,&QComboBox::currentIndexChanged,this,[this]{resetDimensions();refresh();});
        connect(w,&QDoubleSpinBox::valueChanged,this,[this]{if(locked->isChecked()) {QSignalBlocker b(h);h->setValue(w->value()*original().height()/original().width());}refresh();});
        connect(h,&QDoubleSpinBox::valueChanged,this,[this]{if(locked->isChecked()) {QSignalBlocker b(w);w->setValue(h->value()*original().width()/original().height());}refresh();});
        connect(locked,&QCheckBox::toggled,this,[this](bool on){if(on){QSignalBlocker b(h);h->setValue(w->value()*original().height()/original().width());}refresh();});
        connect(type,&QComboBox::currentIndexChanged,this,[this]{refresh();}); connect(dpi,&QSpinBox::valueChanged,this,[this]{refresh();}); connect(keep,&QCheckBox::toggled,this,[this]{refresh();});
        connect(sourceProfile,&QComboBox::currentIndexChanged,this,[this]{refresh();});connect(targetProfile,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        connect(algorithm,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        defaults(); resize(1050,690);
    }
    QString exportedPath() const {return result;}
private:
    OutputArea selectedArea() const {return area->currentIndex()==0?OutputArea::Paper:OutputArea::Canvas;}
    QSizeF original() const {return Output::sizeMm(a.scene,selectedArea());}
    bool rasterTarget() const {return type->currentText()!="svg"&&type->currentText()!="pdf";}
    ArtworkExport options() const {ArtworkExport o; o.area=selectedArea();o.sizeMm={w->value()*u,h->value()*u};o.dpi=dpi->value();o.keepPixels=a.isRaster()&&keep->isChecked();o.smooth=algorithm->currentIndex()==0;o.jpegQuality=quality->value();if(a.isRaster()&&rasterTarget()){o.assignSource=namedProfile(sourceProfile->currentIndex());o.convertTo=namedProfile(targetProfile->currentIndex());}return o;}
    void resetDimensions() {QSignalBlocker b1(w),b2(h);w->setValue(original().width()/u);h->setValue(original().height()/u);}
    void defaults() {
        QSettings s; area->setCurrentIndex(0); type->setCurrentText("png"); name->setText(a.path.isEmpty()?"artwork":QFileInfo(a.path).completeBaseName()+"-export");
        remember->setChecked(s.value("export/remember",true).toBool());
        const auto dir=a.path.isEmpty()?QDir::homePath():QFileInfo(a.path).absolutePath();
        folder->setText(remember->isChecked()?s.value("export/folder",dir).toString():dir);
        locked->setChecked(true); resetDimensions(); keep->setChecked(a.isRaster()); dpi->setValue(300); algorithm->setCurrentIndex(0); quality->setValue(95);sourceProfile->setCurrentIndex(0);targetProfile->setCurrentIndex(0); refresh();
    }
    void refresh() {
        const bool raster=rasterTarget(); keep->setEnabled(raster); dpi->setEnabled(type->currentText()!="svg"&&!(raster&&a.isRaster()&&keep->isChecked()));
        sourceProfile->setEnabled(raster&&a.isRaster());targetProfile->setEnabled(raster&&a.isRaster());profilePreview->setEnabled(raster&&a.isRaster());
        quality->setEnabled(type->currentText()=="jpg"); algorithm->setEnabled(raster&&a.isRaster()&&!keep->isChecked());
        auto n=a.conversionNotes(type->currentText()); const auto o=options();
        artworkPreview->configure(o,type->currentText());
        if (std::abs(o.sizeMm.width()/original().width()-o.sizeMm.height()/original().height())>1e-5) n<<"Different horizontal and vertical scaling will distort the artwork.";
        if (raster && a.isRaster() && !o.keepPixels) n<<"Resampling changes pixel values; interlaced artwork may lose registration.";
        if(o.assignSource.isValid())n<<"Assigning a profile changes interpretation, not pixel values. Make sure it is the intended source color space.";
        if(o.convertTo.isValid())n<<"Converting changes color samples to preserve appearance where representable. Out-of-gamut colors may change; encoder profile retention and printer soft proofing are not guaranteed.";
        notes->setPlainText(n.join("\n\n"));
        try {
            if(o.convertTo.isValid()&&!o.assignSource.isValid()&&!a.pixels.colorSpace().isValid())throw std::runtime_error("Assign the intended source profile before converting untagged RGB");
            auto text=sizeText(o.sizeMm,unit);
            if(raster){const auto sz=exportPixelSize(a,o); text+=QString(" | %1 × %2 px | %3 × %4 effective dpi | up to %5 MiB per decoded buffer")
                .arg(sz.width()).arg(sz.height()).arg(sz.width()*25.4/o.sizeMm.width(),0,'f',2).arg(sz.height()*25.4/o.sizeMm.height(),0,'f',2).arg(double(sz.width())*sz.height()*8/1048576,0,'f',1);}
            else text+=" | Vector where supported; raster sources remain raster";
            summary->setText(text);go->setEnabled(true);
        }catch(const std::exception &e){summary->setText(QString::fromUtf8(e.what()));go->setEnabled(false);}
    }
    void showColorPreview() {
        if(!a.isRaster()||!rasterTarget())return;
        const auto o=options();
        const QColorSpace input=o.assignSource.isValid()?o.assignSource:a.pixels.colorSpace();
        if(!input.isValid()){QMessageBox::information(this,"Color preview","This image is untagged. Choose its intended source interpretation before previewing color conversion.");return;}
        const QColorSpace display(QColorSpace::SRgb);
        // Thumbnail only. Convert both views to the same sRGB display space; the
        // right view additionally passes through the selected output space.
        QImage thumbnail=a.pixels.scaled(QSize(400,320),Qt::KeepAspectRatio,Qt::SmoothTransformation);thumbnail.setColorSpace(input);
        const auto before=thumbnail.convertedToColorSpace(display);
        const auto converted=o.convertTo.isValid()?thumbnail.convertedToColorSpace(o.convertTo):thumbnail;
        const auto after=converted.convertedToColorSpace(display);
        if(before.isNull()||converted.isNull()||after.isNull()){QMessageBox::warning(this,"Color preview","Unable to convert this thumbnail.");return;}
        QDialog d(this);d.setWindowTitle("Color conversion preview");auto *layout=new QVBoxLayout(&d);auto *row=new QHBoxLayout;layout->addLayout(row);
        auto panel=[&](const QString &title,const QImage &image){auto *col=new QVBoxLayout;auto *heading=new QLabel(title,&d);heading->setWordWrap(true);col->addWidget(heading);auto *picture=new QLabel(&d);picture->setPixmap(QPixmap::fromImage(image));picture->setAlignment(Qt::AlignCenter);col->addWidget(picture);row->addLayout(col);};
        panel("Interpreted source (sRGB view)",before);panel("After output conversion (sRGB view)",after);
        const auto left=before.convertToFormat(QImage::Format_RGBA8888),right=after.convertToFormat(QImage::Format_RGBA8888);
        QImage delta(left.size(),QImage::Format_RGB32);qsizetype changed=0,visible=0;
        for(int y=0;y<left.height();++y){const auto *a=left.constScanLine(y),*b=right.constScanLine(y);for(int x=0;x<left.width();++x){const int i=x*4;const int diff=std::max({std::abs(int(a[i])-int(b[i])),std::abs(int(a[i+1])-int(b[i+1])),std::abs(int(a[i+2])-int(b[i+2]))});if(a[i+3]){++visible;if(diff>2)++changed;}const int v=a[i+3]?std::min(255,diff*8):0;delta.setPixel(x,y,qRgb(v,v,v));}}
        panel("Amplified visible difference (8×)",delta);
        auto *note=new QLabel(QString("%1. Both views are displayed in sRGB so they can be compared in the same space. %2% of non-transparent thumbnail pixels differ by more than 2 RGB levels. A smaller gamut can change colors, but changes outside sRGB may be invisible here. This is not an out-of-gamut measurement, calibrated monitor view or printer soft proof. The original file is unchanged.").arg(o.convertTo.isValid()?QString("Output conversion: ")+targetProfile->currentText():QString("No output conversion selected")).arg(visible?100.0*changed/visible:0,0,'f',2),&d);note->setWordWrap(true);layout->addWidget(note);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,&d);layout->addWidget(buttons);connect(buttons,&QDialogButtonBox::rejected,&d,&QDialog::reject);d.exec();
    }
    void runExport() {
        try {
            const auto base=name->text().trimmed(); if(base.isEmpty()||base=="."||base==".."||base.contains('/')||base.contains('\\')||base.contains(':')||QDir::isAbsolutePath(base)) throw std::runtime_error("Enter a file name, not a path");
            if(!QDir(folder->text()).exists()||folder->text().trimmed().isEmpty()) throw std::runtime_error("Choose an existing export directory");
            const auto path=QDir(folder->text()).absoluteFilePath(base+"."+type->currentText());
            // Reject source alias before asking for overwrite permission.
            if(!a.path.isEmpty()&&QFileInfo(path).exists()&&QFileInfo(path).canonicalFilePath()==QFileInfo(a.path).canonicalFilePath()) throw std::runtime_error("Cannot overwrite original artwork");
            if(QFileInfo::exists(path)&&QMessageBox::question(this,"Replace exported file?",path,QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
            auto o=options(); const auto issues=Output::warnings(a.scene);
            if(!issues.isEmpty()&&QMessageBox::warning(this,"Approximate rendering",issues.join("\n")+"\n\nExport anyway?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
            o.allowApproximate=!issues.isEmpty(); if(rasterTarget()&&!approveMemory(this,exportPixelSize(a,o)))return;
            exportArtwork(path,a,o); QSettings s; s.setValue("export/remember",remember->isChecked()); if(remember->isChecked())s.setValue("export/folder",folder->text()); result=path;accept();
        }catch(const std::exception &e){QMessageBox::critical(this,"Export failed",QString::fromUtf8(e.what()));}
    }
    const Artwork &a; QString unit; double u; QString result;
    QComboBox *type,*area,*algorithm,*sourceProfile,*targetProfile;QLineEdit *name,*folder;QCheckBox *remember,*locked,*keep;QDoubleSpinBox *w,*h;QSpinBox *dpi,*quality;QLabel *summary;QPlainTextEdit *notes;QPushButton *go,*profilePreview;ExportArtworkPreview *artworkPreview;
};

// A size-independent thumbnail avoids QLabel pixmap size hints squeezing the
// adjacent description (and the rest of the dialog) at small window sizes.
class BatchArtworkPreview : public QWidget {
public:
    explicit BatchArtworkPreview(QWidget *parent):QWidget(parent) {setMinimumSize(160,120);}
    void setImage(QImage value){image=std::move(value);message.clear();update();}
    void setMessage(const QString &value){image={};message=value;update();}
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.fillRect(rect(),QColor(65,65,70));
        if(image.isNull()){p.setPen(Qt::white);p.drawText(rect().adjusted(8,8,-8,-8),Qt::AlignCenter|Qt::TextWordWrap,message);return;}
        const auto available=size()-QSize(16,16);if(available.isEmpty())return;
        const auto extent=image.size().scaled(available,Qt::KeepAspectRatio);
        p.setRenderHint(QPainter::SmoothPixmapTransform,true);
        p.drawImage(QRect(QPoint((width()-extent.width())/2,(height()-extent.height())/2),extent),image);
    }
private:
    QImage image;QString message="Select a file to preview";
};

class BatchDialog : public QDialog {
public:
    BatchDialog(const QString &initial,QWidget *parent,const QString &targetDirectory={},const QString &initialFile={},const QString &format="png",int resolution=300,bool preserve=true):QDialog(parent) {
        setWindowTitle("Batch conversion"); auto *l=new QVBoxLayout(this); auto *f=new QFormLayout;
        source=new QLineEdit(initial,this); destination=new QLineEdit(targetDirectory.isEmpty()?initial:targetDirectory,this);source->setObjectName("batchSource");destination->setObjectName("batchDestination"); pathRow(source,this,f,"Source directory");pathRow(destination,this,f,"Destination directory");
        type=new QComboBox(this); type->addItems(Artwork::exportFormats());type->setCurrentText(format);f->addRow("Export format",type);
        dpi=new QSpinBox(this);dpi->setObjectName("batchDpi");dpi->setRange(1,9600);dpi->setValue(resolution);f->addRow("DPI for SIG rendering / raster resampling",dpi);
        keep=new QCheckBox("Keep original raster pixels",this);keep->setChecked(preserve);f->addRow(keep);
        approximate=new QCheckBox("Include SIG documents with rendering warnings",this);f->addRow(approximate);
        densityPolicy=new QComboBox(this);densityPolicy->addItems({"Ask for size","Use suggested size (explicitly accepted)","Skip files without explicit density"});f->addRow("Missing or conflicting density",densityPolicy);
        auto *info=new QLabel("Actual source dimensions are preserved. Files with missing or ambiguous density prompt for physical size (or use the selected policy below). Existing files are never overwritten. Encoded output sizes cannot be predicted reliably.",this);info->setWordWrap(true);l->addLayout(f);l->addWidget(info);
        items=new QListWidget(this);items->setObjectName("batchQueue");items->setSelectionMode(QAbstractItemView::ExtendedSelection);items->setTextElideMode(Qt::ElideMiddle);
        auto *queueBody=new QHBoxLayout;l->addLayout(queueBody,1);queueBody->addWidget(items,2);
        auto *previewColumn=new QVBoxLayout;queueBody->addLayout(previewColumn,1);
        auto *title=new QLabel("Selected artwork",this);previewColumn->addWidget(title);
        batchPreview=new BatchArtworkPreview(this);batchPreview->setObjectName("batchArtworkPreview");previewColumn->addWidget(batchPreview,1);
        batchInfo=new QPlainTextEdit(this);batchInfo->setObjectName("batchArtworkInfo");batchInfo->setReadOnly(true);batchInfo->setLineWrapMode(QPlainTextEdit::WidgetWidth);batchInfo->setMinimumHeight(90);batchInfo->setMaximumHeight(120);previewColumn->addWidget(batchInfo);
        connect(items,&QListWidget::currentItemChanged,this,[this](QListWidgetItem *item){previewItem(item);});
        auto *row=new QHBoxLayout;auto *add=new QPushButton("Add files…",this);auto *scan=new QPushButton("Add directory files",this);auto *remove=new QPushButton("Remove selected",this);row->addWidget(add);row->addWidget(scan);row->addWidget(remove);l->addLayout(row);
        connect(add,&QPushButton::clicked,this,[this]{for(const auto &p:QFileDialog::getOpenFileNames(this,"Add artworks",source->text(),Artwork::openFilter()))addPath(p);});
        connect(scan,&QPushButton::clicked,this,[this]{for(const auto &p:QDir(source->text()).entryInfoList({"*.sig","*.png","*.jpg","*.jpeg","*.tif","*.tiff"},QDir::Files))addPath(p.absoluteFilePath());});
        connect(remove,&QPushButton::clicked,this,[this]{for(auto *i:items->selectedItems())delete i;});
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,this);auto *run=buttons->addButton("Convert",QDialogButtonBox::ActionRole);run->setObjectName("batchConvert");l->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);connect(run,&QPushButton::clicked,this,[this]{convert();});if(!initialFile.isEmpty()){addPath(initialFile);items->setCurrentRow(0);}resize(1000,600);
    }
private:
    void previewItem(QListWidgetItem *item) {
        batchPreview->setMessage("Select a file to preview");batchInfo->clear();
        if(!item)return;
        try {
            const auto art=Artwork::load(item->data(Qt::UserRole).toString());
            const auto mm=art.scene.paperSizeMm;
            if(mm.isEmpty())throw std::runtime_error("No preview dimensions");
            const double s=std::min(600.0/mm.width(),600.0/mm.height());
            QImage image(QSize(std::max(1,qRound(mm.width()*s)),std::max(1,qRound(mm.height()*s))),QImage::Format_RGB32);
            image.fill(Qt::white);QPainter painter(&image);painter.setRenderHint(QPainter::SmoothPixmapTransform,true);Output::paint(painter,art.scene,OutputArea::Paper,s,s);painter.end();
            batchPreview->setImage(std::move(image));
            batchInfo->setPlainText(sizeText(mm,unitPreference())+(art.isRaster()&&!art.sizeFromMetadata?" (suggested size; confirmation may be needed)":"")+"\n"+art.explanation+"\nSource preview only");
        }catch(const std::exception &e){batchPreview->setMessage("Preview unavailable");batchInfo->setPlainText(QString::fromUtf8(e.what()));}
    }
    void addPath(const QString &p) {const auto absolute=QFileInfo(p).absoluteFilePath();for(int i=0;i<items->count();++i)if(items->item(i)->data(Qt::UserRole).toString()==absolute)return;auto *item=new QListWidgetItem(QString("%1 — %2 MiB input").arg(QFileInfo(absolute).fileName()).arg(QFileInfo(absolute).size()/1048576.0,0,'f',2),items);item->setData(Qt::UserRole,absolute);item->setToolTip(absolute);}
    void convert() {
        if(items->count()==0)return;
        const QDir out(destination->text());if(destination->text().trimmed().isEmpty()||!out.exists()){QMessageBox::warning(this,"Batch conversion","Choose an existing output directory.");return;}
        // Preflight all interactive decisions before constructing a modal
        // progress dialog. Hiding a window-modal progress dialog is not a
        // reliable way to release its modality across window managers.
        QStringList paths;for(int i=0;i<items->count();++i)paths<<items->item(i)->data(Qt::UserRole).toString();
        const auto format=type->currentText();const int resolution=dpi->value();const bool preserve=keep->isChecked(),allow=approximate->isChecked();const int policy=densityPolicy->currentIndex();
        struct Pending {QString path,target;ArtworkExport options;qint64 bytes,modified;};
        QList<Pending> pending;QStringList report;bool allowWarned=allow,skipWarned=false,stopped=false;
        QSet<QString> destinations;
        for(const auto &p:paths){try{
            const QFileInfo before(p);const auto bytes=before.size(),modified=before.lastModified().toMSecsSinceEpoch();
            auto a=Artwork::load(p);if(a.isRaster()&&!a.sizeFromMetadata){
                if(policy==2)throw std::runtime_error("No explicit density; skipped by selected policy");
                if(policy==0&&!confirmSize(a,this))throw std::runtime_error("Size confirmation cancelled");
            }
            const auto warnings=Output::warnings(a.scene);
            if(!warnings.isEmpty()&&!allowWarned&&!skipWarned){
                const auto choice=QMessageBox::warning(this,"Batch rendering warnings",QString("%1 has rendering warnings:\n%2\n\nInclude documents with rendering warnings in this batch? Choose No to skip warned documents, or Cancel to stop the batch before writing files.").arg(QFileInfo(p).fileName(),warnings.join("\n")),QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel,QMessageBox::No);
                if(choice==QMessageBox::Cancel){report<<"Cancelled during review; no files written.";stopped=true;break;}
                allowWarned=choice==QMessageBox::Yes;skipWarned=!allowWarned;
            }
            if(!warnings.isEmpty()&&!allowWarned)throw std::runtime_error("Approximate rendering declined");
            ArtworkExport o;o.sizeMm=a.scene.paperSizeMm;o.dpi=resolution;o.keepPixels=preserve;o.allowApproximate=allowWarned;
            const auto target=out.absoluteFilePath(QFileInfo(p).completeBaseName()+"-export."+format);
            if(QFileInfo::exists(target)||destinations.contains(target))throw std::runtime_error("Destination exists or is duplicated; skipped");
            if(format!="pdf"&&format!="svg"&&!approveMemory(this,exportPixelSize(a,o)))throw std::runtime_error("Large export not approved");
            destinations.insert(target);pending.append(Pending{p,target,o,bytes,modified});
        }catch(const std::exception &e){report<<QString("Skipped: %1 — %2").arg(p,QString::fromUtf8(e.what()));}}
        if(!stopped&&!pending.isEmpty()){
            // Keep only metadata during preflight, not all decoded images.
            // Reload one at a time; changed files must be reviewed again.
            QProgressDialog progress("Converting…","Stop after current item",0,int(pending.size()),this);
            progress.setWindowModality(Qt::WindowModal);progress.setMinimumDuration(0);progress.setValue(0);
            int i=0;for(const auto &job:pending){if(progress.wasCanceled())break;try{
                const QFileInfo now(job.path);
                if(!now.exists()||now.size()!=job.bytes||now.lastModified().toMSecsSinceEpoch()!=job.modified)throw std::runtime_error("Source changed after review; run conversion again");
                auto a=Artwork::load(job.path);
                if(a.isRaster())a.setPhysicalSize(job.options.sizeMm);
                if(QFileInfo::exists(job.target))throw std::runtime_error("Destination exists; skipped");
                exportArtwork(job.target,a,job.options);report<<QString("OK: %1 (%2 MiB)").arg(job.target).arg(QFileInfo(job.target).size()/1048576.0,0,'f',2);
            }catch(const std::exception &e){report<<QString("Skipped: %1 — %2").arg(job.path,QString::fromUtf8(e.what()));}progress.setValue(++i);}
            if(i<pending.size())report<<"Remaining files not processed.";progress.close();
        }
        QDialog d(this);d.setWindowTitle("Batch results");auto *l=new QVBoxLayout(&d);auto *text=new QPlainTextEdit(report.join("\n"),&d);text->setReadOnly(true);l->addWidget(text);auto *close=new QPushButton("Close",&d);l->addWidget(close);connect(close,&QPushButton::clicked,&d,&QDialog::accept);d.resize(750,400);d.exec();
    }
    QLineEdit *source,*destination;QComboBox *type,*densityPolicy;QSpinBox *dpi;QCheckBox *keep,*approximate;QListWidget *items;BatchArtworkPreview *batchPreview;QPlainTextEdit *batchInfo;
};
inline void showBatchDialog(const QString &source,const QString &destination,const QString &initialFile,const QString &format,int dpi,bool keep,QWidget *parent){BatchDialog dialog(source,parent,destination,initialFile,format,dpi,keep);dialog.exec();}
}
