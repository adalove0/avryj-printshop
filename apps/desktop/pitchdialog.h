#pragma once
#include <avryj-printshop/pitchtest.h>
#include "workflowdialogs.h"
#include "printersetup.h"
#include "diagnosticlog.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSplitter>
#include <QScrollArea>
#include <QScrollBar>
#include <QImageWriter>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QCheckBox>
#include <QTimer>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPainter>
#include <QPrinter>
#include <QFileDialog>
#include <QMessageBox>
#include <QFormLayout>
#include <QSettings>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QKeyEvent>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <cmath>
#include <algorithm>
#include <stdexcept>
namespace desktop {
class PitchPreview : public QWidget {
public:
    PitchPreview(QWidget *parent):QWidget(parent){setMinimumSize(320,300);}
    void showTarget(const avryj_printshop::PitchTarget &t,const QPrinter &p){target=t;auto l=p.pageLayout();l.setUnits(QPageLayout::Millimeter);l.setMode(QPageLayout::StandardMode);page=l.fullRect();printable=l.paintRect();update();}
protected:
    void paintEvent(QPaintEvent *) override {QPainter p(this);p.fillRect(rect(),QColor(65,65,70));if(!page.isValid())return;
        const double s=std::min((width()-24.)/page.width(),(height()-24.)/page.height());if(s<=0)return;p.translate((width()-page.width()*s)/2,(height()-page.height()*s)/2);p.scale(s,s);p.fillRect(page,Qt::white);
        if(!target.image.isNull()){const QRectF r(printable.center()-QPointF(target.sizeMm.width()/2,target.sizeMm.height()/2),target.sizeMm);p.save();p.setClipRect(page);p.setRenderHint(QPainter::SmoothPixmapTransform,true);p.drawImage(r,target.image);p.restore();if(!printable.contains(r)){QPen red(Qt::red);red.setCosmetic(true);p.setPen(red);p.drawRect(r);}}
        QPen pen(QColor(40,130,190),1,Qt::DashLine);pen.setCosmetic(true);p.setPen(pen);p.drawRect(printable);
    }
private:avryj_printshop::PitchTarget target;QRectF page,printable;
};
class PitchDialog : public QDialog {
    using Settings=avryj_printshop::PitchSettings;
public:
    PitchDialog(const QString &directory,QWidget *parent):QDialog(parent),dir(directory),printer(QPrinter::HighResolution){
        setWindowTitle("Lenticular pitch testing — experimental");ensurePreviewPage(printer);auto *layout=new QVBoxLayout(this);
        auto *intro=new QLabel("Generate and print candidate pitches directly. Keep the lens against the print and compare bands. Optical: inspect from the intended viewing distance. Mechanical: experimental thin registration lines; compare with the lens under magnification. Do not scale, rotate or enable borderless expansion in the printer driver.",this);intro->setWordWrap(true);layout->addWidget(intro);
        auto *split=new QSplitter(this);split->setObjectName("pitchSplitter");split->setChildrenCollapsible(false);layout->addWidget(split,1);
        auto *scroll=new QScrollArea(split);scroll->setObjectName("pitchControls");scroll->setWidgetResizable(true);auto *controls=new QWidget(scroll);auto *left=new QVBoxLayout(controls);scroll->setWidget(controls);split->addWidget(scroll);
        auto *form=new QFormLayout;form->setRowWrapPolicy(QFormLayout::WrapLongRows);form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);left->addLayout(form);
        mode=new QComboBox(controls);mode->addItems({"Optical (alternating bands)","Mechanical (experimental registration lines)"});form->addRow("Test type",mode);
        color=new QComboBox(controls);color->addItems({"Black and white","Color"});form->addRow("Pattern",color);
        orientation=new QComboBox(controls);orientation->addItems({"Vertical lenticules","Horizontal lenticules"});form->addRow("Lens orientation",orientation);
        start=lpi(controls);end=lpi(controls);start->setObjectName("pitchStart");end->setObjectName("pitchEnd");form->addRow("First pitch (LPI)",start);form->addRow("Last pitch (LPI)",end);
        count=new QSpinBox(controls);count->setRange(1,61);form->addRow("Candidate count",count);increment=new QLabel(controls);form->addRow("Derived increment",increment);
        w=dimension(controls,unit);h=dimension(controls,unit);for(auto *spin:{w,h})spin->setRange(25/u,1000/u);form->addRow("Sheet width incl. labels",w);form->addRow("Sheet height incl. labels",h);
        dx=new QSpinBox(controls);dy=new QSpinBox(controls);for(auto *spin:{dx,dy})spin->setRange(72,2400);form->addRow("Horizontal sampling DPI",dx);form->addRow("Vertical sampling DPI",dy);
        auto *import=new QPushButton("Inspect / import Lentigram settings…",controls);left->addWidget(import);connect(import,&QPushButton::clicked,this,[this]{importProject();});
        auto *generate=new QPushButton("Generate test preview",controls);generate->setObjectName("pitchGenerate");left->addWidget(generate);connect(generate,&QPushButton::clicked,this,[this]{regenerate();});
        auto *driver=new QPushButton("Printer settings…",controls);left->addWidget(driver);connect(driver,&QPushButton::clicked,this,[this]{choosePrintDestination(printer,this);refresh();});
        auto *right=new QWidget(split);auto *r=new QVBoxLayout(right);preview=new PitchPreview(right);preview->setObjectName("pitchPreview");r->addWidget(preview,1);summary=new QLabel(right);summary->setWordWrap(true);summary->setTextFormat(Qt::PlainText);r->addWidget(summary);split->addWidget(right);split->setStretchFactor(0,0);split->setStretchFactor(1,1);
        auto *results=new QHBoxLayout;layout->addLayout(results);auto *selection=new QFormLayout;results->addLayout(selection,1);best=new QComboBox(this);best->setObjectName("pitchBest");selection->addRow("Observed candidate",best);notes=new QLineEdit(this);notes->setPlaceholderText("Lens, paper, driver settings, observation…");notes->setMaxLength(1000);selection->addRow("Notes",notes);
        auto *recordButtons=new QHBoxLayout;selection->addRow(recordButtons);closest=new QPushButton("Record closest",this);closest->setObjectName("pitchClosest");accepted=new QPushButton("Record accepted",this);recordButtons->addWidget(closest);recordButtons->addWidget(accepted);connect(closest,&QPushButton::clicked,this,[this]{record(false);});connect(accepted,&QPushButton::clicked,this,[this]{record(true);});
        refine=new QPushButton("Refine around selected (10× finer)",this);refine->setObjectName("pitchRefine");selection->addRow(refine);connect(refine,&QPushButton::clicked,this,[this]{refineRange();});
        auto *historyLayout=new QVBoxLayout;results->addLayout(historyLayout,1);historyLayout->addWidget(new QLabel("Experiment history (settings, not images)",this));history=new QListWidget(this);history->setObjectName("pitchHistory");history->setMaximumHeight(112);historyLayout->addWidget(history);auto *historyButtons=new QHBoxLayout;historyLayout->addLayout(historyButtons);
        auto *restore=new QPushButton("Restore",this);auto *fresh=new QPushButton("New session",this);auto *save=new QPushButton("Save session…",this);auto *load=new QPushButton("Load session…",this);historyButtons->addWidget(restore);historyButtons->addWidget(fresh);historyButtons->addWidget(save);historyButtons->addWidget(load);
        connect(restore,&QPushButton::clicked,this,[this]{restoreHistory();});connect(fresh,&QPushButton::clicked,this,[this]{if(!entries.isEmpty()&&QMessageBox::question(this,"Start a new session?","Save the current session first if you want to retain its history. Clear the local history?")!=QMessageBox::Yes)return;entries=QJsonArray();persist();updateHistory();notes->clear();apply(Settings{});});connect(save,&QPushButton::clicked,this,[this]{saveSession();});connect(load,&QPushButton::clicked,this,[this]{loadSession();});
        auto *buttons=new QHBoxLayout;layout->addLayout(buttons);auto *reset=new QPushButton("Reset settings",this);buttons->addWidget(reset);buttons->addStretch();png=new QPushButton("Export PNG…",this);print=new QPushButton("Print test at actual size",this);print->setObjectName("pitchPrint");auto *close=new QPushButton("Close",this);buttons->addWidget(png);buttons->addWidget(print);buttons->addWidget(close);
        connect(reset,&QPushButton::clicked,this,[this]{apply(Settings{});});connect(close,&QPushButton::clicked,this,&QDialog::reject);connect(png,&QPushButton::clicked,this,[this]{exportPng();});connect(print,&QPushButton::clicked,this,[this]{submit();});
        for(auto *spin:{start,end,w,h})connect(spin,&QDoubleSpinBox::valueChanged,this,[this]{invalidate();});for(auto *spin:{count,dx,dy})connect(spin,&QSpinBox::valueChanged,this,[this]{invalidate();});for(auto *combo:{mode,color,orientation})connect(combo,&QComboBox::currentIndexChanged,this,[this]{invalidate();});
        // Restore only recorded history; user controls when a new observation is saved.
        const auto stored=QJsonDocument::fromJson(QSettings().value("lenticular/historyV1").toByteArray());if(stored.isArray())try{entries=validatedHistory(stored.array());}catch(const std::exception &){}updateHistory();
        apply(Settings{});disableDialogDefaults(this);
        // A scroll area's own minimum size hint does not include its form. Use
        // polished controls (including the longest combo option), and reserve
        // space for a vertical scrollbar even when it is not yet visible.
        controls->ensurePolished();
        for(auto *combo:{mode,color,orientation}){
            combo->ensurePolished();
            combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
            combo->setMinimumWidth(combo->sizeHint().width());
        }
        left->activate();
        const int panelMinimum=controls->minimumSizeHint().width()+2*scroll->frameWidth()+scroll->verticalScrollBar()->sizeHint().width();
        scroll->setMinimumWidth(panelMinimum);
        resize(1100,790);
        // Give the settings pane useful width initially; extra space goes to
        // the preview. The handle remains adjustable but cannot hide fields.
        const int initialPanel=std::max(panelMinimum,std::min(controls->sizeHint().width()+2*scroll->frameWidth()+scroll->verticalScrollBar()->sizeHint().width(),width()*45/100));
        split->setSizes({initialPanel,std::max(320,width()-initialPanel)});
    }
protected:void keyPressEvent(QKeyEvent *e) override {if(e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter){e->accept();return;}QDialog::keyPressEvent(e);}
private:
    static QDoubleSpinBox *lpi(QWidget *p){auto *s=new QDoubleSpinBox(p);s->setRange(1,300);s->setDecimals(6);s->setSingleStep(.001);return s;}
    Settings settings()const{Settings s;s.start=start->value();s.end=end->value();s.candidates=count->value();s.sizeMm={w->value()*u,h->value()*u};s.dpiX=dx->value();s.dpiY=dy->value();s.mechanical=mode->currentIndex()==1;s.color=color->currentIndex()==1;s.horizontal=orientation->currentIndex()==1;return s;}
    void apply(const Settings &s){start->setValue(s.start);end->setValue(s.end);count->setValue(s.candidates);w->setValue(s.sizeMm.width()/u);h->setValue(s.sizeMm.height()/u);dx->setValue(s.dpiX);dy->setValue(s.dpiY);mode->setCurrentIndex(s.mechanical?1:0);color->setCurrentIndex(s.color?1:0);orientation->setCurrentIndex(s.horizontal?1:0);invalidate();}
    void invalidate(){target={};best->clear();const auto s=settings();increment->setText(s.candidates>1?QString::number((s.end-s.start)/(s.candidates-1),'f',9)+" LPI":"single candidate");refresh();}
    void refresh(){preview->showTarget(target,printer);QString text=destinationText(printer)+"\nDriver logical DPI: "+QString::number(printer.logicalDpiX())+" × "+QString::number(printer.logicalDpiY());bool ready=!target.image.isNull(),fits=false;
        if(ready){auto l=printer.pageLayout();l.setUnits(QPageLayout::Millimeter);l.setMode(QPageLayout::StandardMode);text+="\nGenerated: "+sizeText(target.sizeMm,unit)+QString(" | %1 × %2 pixels | no app scaling").arg(target.image.width()).arg(target.image.height());try{avryj_printshop::pitchPlacement(target.sizeMm,l.paintRect());fits=true;}catch(const std::exception &e){text+="\n"+QString::fromUtf8(e.what());}if(printer.outputFormat()==QPrinter::NativeFormat&&(printer.logicalDpiX()!=dx->value()||printer.logicalDpiY()!=dy->value()))text+="\nSampling and driver DPI differ; the driver may resample. Verify physically.";if(target.identicalAdjacentBands>0)text+=QString("\n%1 adjacent candidate pairs have identical sampled stripes. Increase sampling DPI or widen the range; these pairs cannot be distinguished on this target.").arg(target.identicalAdjacentBands);text+="\nScreen preview may alias fine stripes; assess the printed sheet, not this thumbnail.";}
        else text+="\nGenerate a new preview after editing settings.";
        summary->setText(text);print->setEnabled(ready&&fits&&printerReady(printer));png->setEnabled(ready);closest->setEnabled(ready);accepted->setEnabled(ready);refine->setEnabled(ready&&count->value()>1);}
    void error(const std::exception &e){QMessageBox::warning(this,"Pitch testing",QString::fromUtf8(e.what()));}
    void regenerate(){try{target=avryj_printshop::generatePitchTarget(settings());best->clear();for(double v:target.pitches)best->addItem(QString::number(v,'f',6),v);best->setCurrentIndex(int(target.pitches.size()/2));refresh();}catch(const std::exception &e){target={};refresh();error(e);}}
    void submit(){try{avryj_printshop::printPitchTarget(printer,target);logPrintEvent(submissionText(printer)+" | pitch test | Qt state: "+printerStateText(printer));QMessageBox::information(this,"Pitch test",submissionText(printer));}catch(const std::exception &e){logPrintEvent("Pitch print failed: "+QString::fromUtf8(e.what()));error(e);}}
    void exportPng(){auto path=QFileDialog::getSaveFileName(this,"Export pitch PNG",dir+"/pitch-test.png","PNG (*.png)");if(path.isEmpty())return;if(!path.endsWith(".png",Qt::CaseInsensitive))path+=".png";if(QFileInfo::exists(path)){QMessageBox::warning(this,"Export","Choose a new file name; existing files are not overwritten.");return;}QSaveFile f(path);if(!f.open(QIODevice::WriteOnly)||!target.image.save(&f,"PNG")||!f.commit())QMessageBox::warning(this,"Export","Cannot save pitch PNG");}
    void updateHistory(){history->clear();for(const auto &v:entries){const auto o=v.toObject();const auto s=o.value("settings").toObject();history->addItem(QString("%1 | %2 | %3 LPI").arg(s.value("mechanical").toBool()?"Mechanical":"Optical",o.value("result").toString(),QString::number(o.value("pitch").toDouble(),'f',6)));history->item(history->count()-1)->setToolTip(o.value("notes").toString());}}
    void persist(){QSettings().setValue("lenticular/historyV1",QJsonDocument(entries).toJson(QJsonDocument::Compact));}
    void record(bool ok){if(best->currentIndex()<0||target.image.isNull())return;if(entries.size()>=200){QMessageBox::warning(this,"History","History is full (200 tests). Save it as a session before starting a new one.");return;}entries.append(QJsonObject{{"settings",avryj_printshop::pitchSettingsJson(settings())},{"pitch",best->currentData().toDouble()},{"result",ok?"accepted":"closest"},{"notes",notes->text()},{"date",QDateTime::currentDateTime().toString(Qt::ISODate)},{"driver",destinationText(printer)},{"driverDpiX",printer.logicalDpiX()},{"driverDpiY",printer.logicalDpiY()},{"page",printer.pageLayout().pageSize().name()},{"generator",1}});persist();updateHistory();history->setCurrentRow(history->count()-1);}
    void refineRange(){if(best->currentIndex()<0)return;auto s=settings();const double center=best->currentData().toDouble(),step=(s.end-s.start)/(s.candidates-1)/10.0;const double half=step*(s.candidates-1)/2; if(step<.000001){QMessageBox::information(this,"Refine","Already at the six-decimal input limit.");return;}s.start=std::max(1.0,center-half);s.end=std::min(300.0,center+half);apply(s);regenerate();}
    static QJsonArray validatedHistory(const QJsonArray &array){if(array.size()>200)throw std::runtime_error("Session history exceeds 200 records");for(const auto &v:array){const auto o=v.toObject();const auto s=avryj_printshop::pitchSettingsFromJson(o.value("settings").toObject());const double p=o.value("pitch").toDouble(-1);const auto candidates=avryj_printshop::pitchCandidates(s);bool found=false;for(double c:candidates)if(std::abs(c-p)<1e-8)found=true;if(!found||o.value("generator").toInt()!=1||(o.value("result").toString()!="accepted"&&o.value("result").toString()!="closest"))throw std::runtime_error("Invalid or unsupported session history record");}return array;}
    void restoreHistory(){const int i=history->currentRow();if(i<0)return;try{const auto o=entries.at(i).toObject();apply(avryj_printshop::pitchSettingsFromJson(o.value("settings").toObject()));notes->setText(o.value("notes").toString());regenerate();for(int j=0;j<best->count();++j)if(std::abs(best->itemData(j).toDouble()-o.value("pitch").toDouble())<1e-8)best->setCurrentIndex(j);}catch(const std::exception &e){error(e);}}
    void saveSession(){auto path=QFileDialog::getSaveFileName(this,"Save pitch session",dir+"/pitch-session.json","Pitch session (*.json)");if(path.isEmpty())return;if(!path.endsWith(".json",Qt::CaseInsensitive))path+=".json";if(QFileInfo::exists(path)){QMessageBox::warning(this,"Save session","Choose a new file name; existing files are not overwritten.");return;}QSaveFile f(path);auto data=QJsonDocument(QJsonObject{{"schema","avryj-pitch-session-v1"},{"history",entries},{"current",avryj_printshop::pitchSettingsJson(settings())}}).toJson();if(!f.open(QIODevice::WriteOnly)||f.write(data)!=data.size()||!f.commit())QMessageBox::warning(this,"Save session","Cannot save session");}
    void loadSession(){const auto path=QFileDialog::getOpenFileName(this,"Load pitch session",dir,"Pitch session (*.json)");if(path.isEmpty())return;try{QFile f(path);if(!f.open(QIODevice::ReadOnly)||f.size()>1024*1024)throw std::runtime_error("Cannot read session or exceeds 1 MiB");QJsonParseError e;const auto o=QJsonDocument::fromJson(f.readAll(),&e).object();if(e.error!=QJsonParseError::NoError||o.value("schema").toString()!="avryj-pitch-session-v1"||!o.value("history").isArray())throw std::runtime_error("Unsupported session file");auto list=validatedHistory(o.value("history").toArray());const auto s=avryj_printshop::pitchSettingsFromJson(o.value("current").toObject());if(!entries.isEmpty()&&QMessageBox::question(this,"Replace displayed history?","Save the current history first if you want to keep it. Load this session instead?")!=QMessageBox::Yes)return;entries=list;persist();updateHistory();apply(s);}catch(const std::exception &e){error(e);}}
    void importProject(){const auto path=QFileDialog::getOpenFileName(this,"Inspect Lentigram project",dir,"Lentigram (*.lentigram)");if(path.isEmpty())return;try{const auto info=avryj_printshop::inspectLentigram(path);QDialog d(this);d.setWindowTitle("Lentigram — read only");auto *l=new QVBoxLayout(&d);auto *text=new QPlainTextEdit(info.report,&d);text->setReadOnly(true);l->addWidget(text);auto *note=new QLabel("Importing uses the stored range, size and DPI. Candidate count is not stored in the observed sample; 11 is an editable suggestion. No assets are loaded or modified.",&d);note->setWordWrap(true);l->addWidget(note);auto *b=new QDialogButtonBox(QDialogButtonBox::Close,&d);auto *opt=b->addButton("Use optical settings",QDialogButtonBox::ActionRole);auto *mech=b->addButton("Use mechanical settings",QDialogButtonBox::ActionRole);l->addWidget(b);connect(b,&QDialogButtonBox::rejected,&d,&QDialog::reject);connect(opt,&QPushButton::clicked,&d,[&]{try{apply(avryj_printshop::settingsFromLentigram(info,false));d.accept();}catch(const std::exception &e){error(e);}});connect(mech,&QPushButton::clicked,&d,[&]{try{apply(avryj_printshop::settingsFromLentigram(info,true));d.accept();}catch(const std::exception &e){error(e);}});disableDialogDefaults(&d);d.resize(700,550);d.exec();}catch(const std::exception &e){error(e);}}
    QString dir,unit=unitPreference();double u=mmPerUnit(unit);QPrinter printer;QComboBox *mode,*color,*orientation,*best;QDoubleSpinBox *start,*end,*w,*h;QSpinBox *count,*dx,*dy;QLabel *increment,*summary;PitchPreview *preview;QLineEdit *notes;QListWidget *history;QPushButton *closest,*accepted,*refine,*png,*print;avryj_printshop::PitchTarget target;QJsonArray entries;
};
}
