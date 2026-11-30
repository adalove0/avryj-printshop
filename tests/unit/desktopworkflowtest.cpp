// Offscreen widget-level regression tests. No physical printing or dialogs that
// require human input. Settings are isolated from the artist's installation.
#include "../../apps/desktop/precisionprint.h"
#include "../../apps/desktop/sheetdialog.h"
#include "../../apps/desktop/pitchdialog.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTextStream>
#include <QTimer>
#include <QProgressDialog>
#include <cmath>
#include <stdexcept>
using namespace avryj_printshop;
using namespace desktop;
namespace {
void check(bool ok,const char *message){if(!ok)throw std::runtime_error(message);}
void near(double actual,double expected,const char *message){check(std::abs(actual-expected)<0.00002,message);}
template<class T> T *control(QObject &parent,const char *name){auto *result=parent.findChild<T *>(QString::fromLatin1(name));check(result,name);return result;}
void batchPreflight(const QString &directory,const QString &fixture){
    // Use a genuine warned SIG, even when all requested fonts are installed.
    const auto input=directory+"/warned.sig",output=directory+"/warned-export.png";
    check(QFile::copy(fixture,input),"Copy warned SIG fixture");
    check(!Output::warnings(Artwork::load(input).scene).isEmpty(),"SIG must require review");
    BatchDialog batch(directory,nullptr,directory,input,"png",72,true);
    batch.show();QApplication::processEvents();
    auto *info=control<QPlainTextEdit>(batch,"batchArtworkInfo");
    check(info->isVisible()&&!info->toPlainText().isEmpty(),"Batch metadata has dedicated visible panel");
    auto *convert=control<QPushButton>(batch,"batchConvert");
    for(bool approve:{false,true}){
        bool sawWarning=false,sawResults=false,overlap=false;
        QTimer responder;responder.setInterval(20);
        QObject::connect(&responder,&QTimer::timeout,&batch,[&]{
            for(auto *widget:QApplication::topLevelWidgets()){
                if(!widget->isVisible())continue;
                if(widget->windowTitle()=="Batch rendering warnings"){
                    sawWarning=true;
                    for(auto *other:QApplication::topLevelWidgets())if(other->isVisible()&&qobject_cast<QProgressDialog *>(other))overlap=true;
                    if(auto *message=qobject_cast<QMessageBox *>(widget))message->button(approve?QMessageBox::Yes:QMessageBox::Cancel)->click();
                }else if(widget->windowTitle()=="Batch results"){
                    sawResults=true;if(auto *result=qobject_cast<QDialog *>(widget))result->accept();
                }
            }
        });
        responder.start();convert->click();responder.stop();
        check(sawWarning&&sawResults&&!overlap,"Review prompt must precede progress dialog");
        check(QFileInfo::exists(output)==approve,"Cancel writes nothing; approval converts warned SIG");
    }
    batch.close();
}
void checkPitchPanel(PitchDialog &dialog){
    auto *scroll=control<QScrollArea>(dialog,"pitchControls");
    auto *split=control<QSplitter>(dialog,"pitchSplitter");
    auto checkWidth=[&]{
        QApplication::processEvents();
        check(scroll->horizontalScrollBar()->maximum()==0,"Pitch settings fit without horizontal scrolling");
        check(scroll->viewport()->width()>=scroll->widget()->minimumSizeHint().width(),"Pitch settings viewport fits form minimum");
        for(auto *combo:scroll->widget()->findChildren<QComboBox *>())
            check(combo->width()>=combo->sizeHint().width(),"Pitch combo displays its longest option");
    };
    checkWidth();
    // Simulate moving the splitter all the way left, then a smaller window.
    split->setSizes({1,10000});checkWidth();
    dialog.resize(dialog.minimumSizeHint().expandedTo(QSize(850,600)));checkWidth();
}
void pitchGui(const QString &directory){
    PitchDialog dialog(directory,nullptr);dialog.show();QApplication::processEvents();
    checkPitchPanel(dialog);
    auto *print=control<QPushButton>(dialog,"pitchPrint");check(!print->isEnabled(),"No pitch print until generation");
    control<QPushButton>(dialog,"pitchGenerate")->click();auto *best=control<QComboBox>(dialog,"pitchBest");check(best->count()==11,"Generated pitch candidates");
    control<QPushButton>(dialog,"pitchClosest")->click();check(control<QListWidget>(dialog,"pitchHistory")->count()==1,"Record closest pitch");
    control<QPushButton>(dialog,"pitchRefine")->click();check(best->count()==11,"Refined pitch candidates");
    auto *start=control<QDoubleSpinBox>(dialog,"pitchStart");start->setValue(start->value()-0.001);check(!print->isEnabled()&&best->count()==0,"Edited settings invalidate target");dialog.close();
    // Larger system fonts are a useful proxy for Windows accessibility text
    // scaling (not a substitute for an actual Surface/DPI acceptance test).
    const auto oldFont=QApplication::font();auto largeFont=oldFont;
    if(oldFont.pointSizeF()>0)largeFont.setPointSizeF(oldFont.pointSizeF()*1.25);
    else largeFont.setPixelSize(std::max(1,int(oldFont.pixelSize()*1.25)));
    QApplication::setFont(largeFont);
    {PitchDialog large(directory,nullptr);large.show();QApplication::processEvents();checkPitchPanel(large);large.close();}
    QApplication::setFont(oldFont);
}
void traceRegression(const QString &directory){
    printTracePath()=directory+"/trace.log";
    tracePrintStep("Printer settings: entering dialog");
    tracePrintStep("Precision preview: reading page layout");
    const auto trace=printTraceReport();
    check(trace.indexOf("entering dialog")>=0&&trace.indexOf("reading page layout")>trace.indexOf("entering dialog"),"Trace checkpoints persisted in order of operations");
    QFile file(printTracePath());check(file.open(QIODevice::WriteOnly|QIODevice::Truncate),"Prepare bounded trace");
    check(file.write(QByteArray(128*1024,'x'))==128*1024,"Write large trace");file.close();
    tracePrintStep("Application started");
    check(printTraceReport().contains("Application started")&&QFileInfo(printTracePath()).size()<1024,"Trace resets at size limit");
    printTracePath().clear();
}
void exercise(const QString &directory){
    QSettings settings;settings.setValue("display/unit","mm");settings.setValue("export/remember",false);
    Artwork a;a.scene=Output::compactCalibrationScene();a.path=directory+"/sample.sig";
    ExportDialog exportDialog(a,nullptr);
    auto *exportPreview=control<QWidget>(exportDialog,"exportArtworkPreview");
    exportPreview->resize(400,400);const auto exportImage=exportPreview->grab().toImage();
    check(!exportImage.isNull()&&exportImage.pixelColor(exportImage.width()/2,exportImage.height()/2)==QColor(Qt::black),"Export preview paints calibration artwork");
    auto *dpi=control<QSpinBox>(exportDialog,"exportDpi");auto *name=control<QLineEdit>(exportDialog,"exportName");
    check(dpi->value()==300,"Default export DPI");dpi->setValue(777);name->setText("custom");
    control<QPushButton>(exportDialog,"exportReset")->click();check(dpi->value()==300&&name->text()=="sample-export","Export resets all fields");
    BatchDialog batch(directory,nullptr,directory+"/out",a.path,"png",777,true);
    check(control<QListWidget>(batch,"batchQueue")->count()==1,"Batch seeded with loaded artwork");
    check(control<QLineEdit>(batch,"batchDestination")->text()==directory+"/out","Batch destination carried over");
    check(control<QSpinBox>(batch,"batchDpi")->value()==777,"Batch DPI carried over");
    QPrinter printer(QPrinter::HighResolution);printer.setOutputFormat(QPrinter::PdfFormat);
    check(printer.setPageLayout(QPageLayout(QPageSize(QPageSize::Letter),QPageLayout::Portrait,QMarginsF(5,5,5,5),QPageLayout::Millimeter)),"PDF test printer geometry");
    SheetDialog sheet(a,printer,directory,nullptr);
    check(control<QWidget>(sheet,"sheetArtworkPreview")!=nullptr,"Sheet preview exists before destination selection");
    check(!printerReady(printer),"PDF printer without destination cannot submit");
    auto *w=control<QDoubleSpinBox>(sheet,"sheetWidth"),*h=control<QDoubleSpinBox>(sheet,"sheetHeight");
    auto *sx=control<QDoubleSpinBox>(sheet,"sheetScaleX"),*sy=control<QDoubleSpinBox>(sheet,"sheetScaleY");
    const auto orig=a.scene.canvasSizeMm();near(w->value(),orig.width(),"Original sheet width");
    sx->setValue(50);near(w->value(),orig.width()/2,"Percent changes width");near(h->value(),orig.height()/2,"Aspect lock changes height");near(sy->value(),50,"Linked percentage");
    control<QCheckBox>(sheet,"sheetAspectLock")->setChecked(false);h->setValue(orig.height()*0.75);near(sy->value(),75,"Height changes percentage");near(sx->value(),50,"Unlocked x unchanged");
    auto *grid=control<QDoubleSpinBox>(sheet,"sheetGridSpacing");check(!grid->isEnabled(),"Grid disabled when snap off");control<QCheckBox>(sheet,"sheetSnap")->setChecked(true);check(grid->isEnabled(),"Grid enabled when snap on");grid->setValue(4);
    control<QCheckBox>(sheet,"sheetShowGrid")->setChecked(true);control<QCheckBox>(sheet,"sheetSnap")->setChecked(false);check(grid->isEnabled(),"Visible grid works without snapping");
    control<QPushButton>(sheet,"sheetReset")->click();near(sx->value(),100,"Sheet reset x");near(sy->value(),100,"Sheet reset y");near(grid->value(),1,"Sheet reset grid");check(!grid->isEnabled(),"Sheet reset snap");
    PrecisionPrintDialog precision(a.scene,printer,nullptr);
    auto *precisionPreview=control<QWidget>(precision,"precisionArtworkPreview");
    precisionPreview->resize(400,400);const auto printImage=precisionPreview->grab().toImage();
    check(!printImage.isNull()&&printImage.pixelColor(printImage.width()/2,printImage.height()/2)==QColor(Qt::black),"Precision preview paints centered artwork before destination selection");
    control<QComboBox>(precision,"precisionAnchor")->setCurrentIndex(2);control<QDoubleSpinBox>(precision,"precisionOffsetX")->setValue(10);near(precision.placement().offsetMm.x(),10,"Millimeter offset");
    control<QDoubleSpinBox>(precision,"precisionScale")->setValue(50);near(precision.placement().scale,0.5,"Explicit scale");
    control<QPushButton>(precision,"precisionReset")->click();near(precision.placement().scale,1,"Scale reset");check(precision.placement().anchor==PrintAnchor::CenterPrintable,"Precision reset anchor");
    settings.setValue("display/unit","in");PrecisionPrintDialog inches(a.scene,printer,nullptr);control<QComboBox>(inches,"precisionAnchor")->setCurrentIndex(2);control<QDoubleSpinBox>(inches,"precisionOffsetX")->setValue(1);near(inches.placement().offsetMm.x(),25.4,"Inch offset mapped to mm");
    ProfileDialog profile({"",OutputArea::Canvas,{PrintAnchor::Custom,{8,9}},""},printer,nullptr);
    control<QDoubleSpinBox>(profile,"profileScale")->setValue(65);control<QLineEdit>(profile,"profileName")->setText("Plain Letter");control<QPlainTextEdit>(profile,"profileNotes")->setPlainText("Plain paper, no fit to page");control<QPushButton>(profile,"profileSave")->click();
    const auto profiles=readPrinterProfiles(settings);check(profiles.size()==1&&profiles.first().name=="Plain Letter","GUI saved profile");near(profiles.first().placement.offsetMm.x(),8,"Profile unit conversion");near(profiles.first().placement.scale,0.65,"Profile scale via GUI");
    // A real, ready PDF destination allows an accidental dispatch to be detected
    // without sending anything to a physical printer.
    const auto destination=directory+"/must-not-print.pdf";printer.setOutputFileName(destination);
    SheetDialog guarded(a,printer,directory,nullptr);guarded.show();QApplication::processEvents();
    auto *guardGrid=control<QDoubleSpinBox>(guarded,"sheetGridSpacing");control<QCheckBox>(guarded,"sheetShowGrid")->setChecked(true);guardGrid->setFocus();
    auto pressReturn=[](QWidget *widget){QKeyEvent down(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(widget,&down);QKeyEvent up(QEvent::KeyRelease,Qt::Key_Return,Qt::NoModifier);QApplication::sendEvent(widget,&up);QApplication::processEvents();};
    pressReturn(guardGrid);pressReturn(control<QPushButton>(guarded,"sheetPrint"));pressReturn(&guarded);
    check(guarded.result()!=QDialog::Accepted&&!QFileInfo::exists(destination),"Enter never submits sheet print");guarded.close();
    PrecisionPrintDialog guardedPrecision(a.scene,printer,nullptr);guardedPrecision.show();QApplication::processEvents();
    pressReturn(control<QDoubleSpinBox>(guardedPrecision,"precisionScale"));pressReturn(control<QPushButton>(guardedPrecision,"precisionPrint"));pressReturn(&guardedPrecision);
    check(guardedPrecision.result()!=QDialog::Accepted,"Enter never accepts precision print");
    auto *precisionPrint=control<QPushButton>(guardedPrecision,"precisionPrint");
    check(precisionPrint->isEnabled(),"Precision print enabled with ready PDF destination");
    // Clearing a PDF filename may switch QPrinter to NativeFormat when a
    // system printer exists. Force the intended no-destination PDF state
    // explicitly so this test is independent of installed printers.
    printer.setOutputFileName(QString());
    printer.setOutputFormat(QPrinter::PdfFormat);
    check(printer.outputFormat()==QPrinter::PdfFormat&&printer.outputFileName().isEmpty(),"Test setup: PDF destination removed");
    check(!printerReady(printer),"Test setup: removed destination cannot submit");
    precisionPrint->click();
    check(guardedPrecision.result()!=QDialog::Accepted,"Revalidate removed destination: dialog must not accept");
    check(!precisionPrint->isEnabled(),"Revalidate removed destination: print button must disable");
    check(!QFileInfo::exists(destination),"Removed destination must not create a PDF");
    guardedPrecision.close();
    printer.setOutputFileName(destination);
    check(printer.setPageLayout(QPageLayout(QPageSize(QPageSize::Letter),QPageLayout::Portrait,QMarginsF(5,5,5,5),QPageLayout::Millimeter)),"Restore PDF test printer geometry");
    bool confirm=false;
    PrecisionPrintDialog reconnect(a.scene,printer,nullptr,[&confirm](QPrinter &,QWidget *){return confirm;});
    auto *reconnectPrint=control<QPushButton>(reconnect,"precisionPrint");
    auto *reconnectSettings=control<QPushButton>(reconnect,"precisionPrinterSettings");
    auto *reconnectScale=control<QDoubleSpinBox>(reconnect,"precisionScale");
    check(reconnectPrint->isEnabled(),"Ready before printer settings cancellation");
    reconnectScale->setValue(75);
    reconnectSettings->click();
    check(!reconnectPrint->isEnabled(),"Cancelled settings invalidate print authorization");
    near(reconnect.placement().scale,0.75,"Cancelled settings preserve artwork scale");
    reconnectScale->setValue(65);
    check(!reconnectPrint->isEnabled(),"Placement edits cannot reenable unconfirmed printer");
    confirm=true;reconnectSettings->click();
    check(reconnectPrint->isEnabled(),"Confirmed settings reenable valid printer");
    near(reconnect.placement().scale,0.65,"Confirmed settings preserve edited artwork scale");
}
}
int main(int argc,char **argv){QApplication app(argc,argv);QTemporaryDir dir;try{check(dir.isValid(),"Temporary settings directory");QSettings::setDefaultFormat(QSettings::IniFormat);QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());QCoreApplication::setOrganizationName("avryj-test-isolated");QCoreApplication::setApplicationName("desktop-workflow");traceRegression(dir.path());exercise(dir.path());pitchGui(dir.path());check(argc==2,"Expected warned fixture argument");batchPreflight(dir.path(),QString::fromLocal8Bit(argv[1]));return 0;}catch(const std::exception &e){QTextStream(stderr)<<e.what()<<'\n';return 1;}}
