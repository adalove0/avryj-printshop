#pragma once
#include "printerprofiles.h"
#include "workflowdialogs.h"
#include <QPrinter>

namespace desktop {
class ProfileDialog : public QDialog {
public:
    ProfileDialog(const PrinterProfile &current,const QPrinter &printer,QWidget *parent)
        : QDialog(parent),initial(current),unit(unitPreference()),u(mmPerUnit(unit)) {
        QSettings settings;profiles=readPrinterProfiles(settings);
        setWindowTitle("Printer placement profiles");auto *layout=new QVBoxLayout(this);
        auto *intro=new QLabel("Save reusable Avryj Printshop placement settings. Driver instructions are reminders only: select the actual paper, media and resolution in the printer driver before printing.",this);intro->setWordWrap(true);layout->addWidget(intro);
        auto *live=new QLabel(QString("Current driver: %1 | %2 | %3 × %4 logical DPI").arg(printer.printerName(),printer.pageLayout().pageSize().name()).arg(printer.logicalDpiX()).arg(printer.logicalDpiY()),this);live->setTextFormat(Qt::PlainText);live->setWordWrap(true);layout->addWidget(live);
        auto *form=new QFormLayout;list=new QComboBox(this);form->addRow("Saved profile",list);
        name=new QLineEdit(this);name->setMaxLength(120);name->setObjectName("profileName");form->addRow("Profile name",name);
        area=new QComboBox(this);area->addItems({"Artwork canvas","Full document paper"});form->addRow("Source",area);
        anchor=new QComboBox(this);anchor->addItems({"Center in printable area","Top left of printable area","Custom offset from paper edge"});form->addRow("Placement",anchor);
        x=dimension(this,unit);y=dimension(this,unit);for(auto *s:{x,y})s->setRange(-5000/u,5000/u);
        form->addRow("Source left",x);form->addRow("Source top",y);
        scale=new QDoubleSpinBox(this);scale->setObjectName("profileScale");scale->setRange(0.001,10000);scale->setDecimals(3);scale->setSuffix(" %");form->addRow("Artwork scale",scale);
        notes=new QPlainTextEdit(this);notes->setPlaceholderText("Example: Canon MG2522, Letter, plain paper, 600 dpi; disable fit to page.");notes->setMaximumHeight(110);notes->setObjectName("profileNotes");form->addRow("Driver instructions",notes);layout->addLayout(form);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,this);auto *save=buttons->addButton("Save profile",QDialogButtonBox::ActionRole);save->setObjectName("profileSave");auto *remove=buttons->addButton("Delete saved profile",QDialogButtonBox::ActionRole);auto *apply=buttons->addButton("Use placement",QDialogButtonBox::AcceptRole);layout->addWidget(buttons);
        connect(list,&QComboBox::currentIndexChanged,this,[this](int i){load(i<=0?initial:profiles.at(i-1));});
        connect(anchor,&QComboBox::currentIndexChanged,this,[this]{offsetEnabled();});
        connect(save,&QPushButton::clicked,this,[this]{saveProfile();});
        connect(remove,&QPushButton::clicked,this,[this]{removeProfile();});
        connect(apply,&QPushButton::clicked,this,[this]{result=edited();if(result.name.isEmpty())result.name="Current placement";if(!validProfile(result)){QMessageBox::warning(this,"Invalid profile","Check placement and profile notes (4096 characters maximum).");return;}accept();});
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        rebuild(0);resize(660,420);
    }
    PrinterProfile selected()const{return result;}
private:
    void offsetEnabled(){const bool custom=anchor->currentIndex()==2;x->setEnabled(custom);y->setEnabled(custom);}
    void load(const PrinterProfile &p){using namespace avryj_printshop;name->setText(p.name);area->setCurrentIndex(p.area==OutputArea::Canvas?0:1);anchor->setCurrentIndex(p.placement.anchor==PrintAnchor::CenterPrintable?0:p.placement.anchor==PrintAnchor::TopLeftPrintable?1:2);x->setValue(p.placement.offsetMm.x()/u);y->setValue(p.placement.offsetMm.y()/u);scale->setValue(p.placement.scale*100);notes->setPlainText(p.driverNotes);offsetEnabled();}
    PrinterProfile edited()const{using namespace avryj_printshop;return {name->text().trimmed(),area->currentIndex()==0?OutputArea::Canvas:OutputArea::Paper,{anchor->currentIndex()==0?PrintAnchor::CenterPrintable:anchor->currentIndex()==1?PrintAnchor::TopLeftPrintable:PrintAnchor::Custom,{x->value()*u,y->value()*u},scale->value()/100},notes->toPlainText()};}
    void rebuild(int i){QSignalBlocker block(list);list->clear();list->addItem("Current placement / new profile");for(const auto &p:profiles)list->addItem(p.name);list->setCurrentIndex(i);load(i<=0?initial:profiles.at(i-1));}
    bool persist(const QList<PrinterProfile> &updated){QSettings settings;if(!writePrinterProfiles(settings,updated)){QMessageBox::warning(this,"Profiles","Could not save profiles. Check the name, limits and settings storage.");return false;}profiles=updated;return true;}
    void saveProfile(){const auto p=edited();if(!validProfile(p)){QMessageBox::warning(this,"Invalid profile","Enter a name and valid settings (notes up to 4096 characters).");return;}auto updated=profiles;int i=0;for(;i<updated.size();++i)if(updated[i].name==p.name)break;if(i<updated.size()){if(QMessageBox::question(this,"Replace profile?",QString("Save changes to %1?").arg(p.name),QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;updated[i]=p;}else updated.append(p);if(persist(updated))rebuild(i+1);}
    void removeProfile(){const int i=list->currentIndex()-1;if(i<0||i>=profiles.size())return;if(QMessageBox::question(this,"Delete profile?",profiles[i].name,QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;auto updated=profiles;updated.removeAt(i);if(persist(updated))rebuild(0);}
    PrinterProfile initial,result;QList<PrinterProfile> profiles;QString unit;double u;QComboBox *list,*area,*anchor;QLineEdit *name;QDoubleSpinBox *x,*y,*scale;QPlainTextEdit *notes;
};
}
