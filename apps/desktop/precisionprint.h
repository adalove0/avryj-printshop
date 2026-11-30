#pragma once

#include <avryj-printshop/printlayout.h>
#include "diagnosticlog.h"
#include "printersetup.h"
#include "profiledialog.h"
#include <QClipboard>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPrinter>
#include <QPrintDialog>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <functional>

inline void showPrinterDiagnostics(QWidget *parent, const QPrinter &printer)
{
    QDialog dialog(parent);
    dialog.setWindowTitle("Printer diagnostics");
    auto *layout = new QVBoxLayout(&dialog);
    auto *text = new QPlainTextEdit(avryj_printshop::printerDiagnostics(printer)+"\n\nSession print events (submitted is not proof of physical printing):\n"+printEvents().join("\n"), &dialog);
    text->setReadOnly(true);
    layout->addWidget(text);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto *copy = buttons->addButton("Copy report", QDialogButtonBox::ActionRole);
    QObject::connect(copy,&QPushButton::clicked,&dialog,[text]{ QApplication::clipboard()->setText(text->toPlainText()); });
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    layout->addWidget(buttons);
    dialog.resize(680,500);
    dialog.exec();
}

class PrecisionPreview : public QWidget {
public:
    explicit PrecisionPreview(const avryj_printshop::PmwScene &scene, QWidget *parent)
        : QWidget(parent), m_scene(scene) { setMinimumSize(320,340); }
    void setPlan(const avryj_printshop::PrintPlan &plan, avryj_printshop::OutputArea area) {
        m_plan=plan; m_area=area; update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(),QColor(65,65,70));
        const auto page=m_plan.pageMm;
        if (page.isEmpty()) return;
        const double s=std::min((width()-24.0)/page.width(),(height()-24.0)/page.height());
        if (s<=0) return;
        p.translate((width()-page.width()*s)/2,(height()-page.height()*s)/2);
        p.fillRect(QRectF(0,0,page.width()*s,page.height()*s),Qt::white);
        // Show the requested placement even when it cannot be printed. The red
        // outline identifies the rejected geometry; this is only a preview.
        if (m_plan.valid()) avryj_printshop::paintPlaced(p,m_scene,m_area,m_plan,s,s);
        else if (!m_plan.sourceMm.isEmpty()) {
            p.save(); p.setClipRect(QRectF(0,0,page.width()*s,page.height()*s));
            p.translate(m_plan.sourceMm.topLeft()*s);
            const auto original=avryj_printshop::Output::sizeMm(m_scene,m_area);
            avryj_printshop::Output::paint(p,m_scene,m_area,s*m_plan.sourceMm.width()/original.width(),s*m_plan.sourceMm.height()/original.height()); p.restore();
        }
        auto scaled=[s](const QRectF &r){return QRectF(r.x()*s,r.y()*s,r.width()*s,r.height()*s);};
        p.setPen(QPen(QColor(30,130,180),1,Qt::DashLine));
        p.drawRect(scaled(m_plan.printableMm));
        if (!m_plan.valid() && !m_plan.artworkMm.isEmpty()) {
            p.setClipRect(scaled(page));
            p.setPen(QPen(Qt::red,2));
            p.drawRect(scaled(m_plan.artworkMm));
        }
    }
private:
    const avryj_printshop::PmwScene &m_scene;
    avryj_printshop::PrintPlan m_plan;
    avryj_printshop::OutputArea m_area=avryj_printshop::OutputArea::Canvas;
};

class PrecisionPrintDialog : public QDialog {
public:
    using PrinterChooser = std::function<bool(QPrinter &, QWidget *)>;
    PrecisionPrintDialog(const avryj_printshop::PmwScene &scene, QPrinter &printer, QWidget *parent,
                         PrinterChooser choosePrinter=desktop::choosePrintDestination)
        : QDialog(parent), m_scene(scene), m_printer(printer)
    {
        setWindowTitle("Precision print — size and placement");
        auto *layout=new QVBoxLayout(this);
        auto *intro=new QLabel("Review the artwork first. Use Printer settings to select paper, media and printer. "
                               "Artwork stays at 100% unless you change the scale explicitly. Turn off any scaling or borderless expansion in the driver.",this);
        intro->setWordWrap(true); layout->addWidget(intro);
        auto *body=new QHBoxLayout;layout->addLayout(body,1);
        auto *controls=new QVBoxLayout;body->addLayout(controls,1);
        auto *form=new QFormLayout;
        m_area=new QComboBox(this); m_area->addItems({"Artwork canvas (no document margins)","Full document paper"});
        form->addRow("Source",m_area);
        m_anchor=new QComboBox(this); m_anchor->addItems({"Center in printable area","Top left of printable area","Custom offset from paper edge"});
        form->addRow("Placement",m_anchor);
        m_x=desktop::dimension(this,m_unit); m_y=desktop::dimension(this,m_unit);
        m_x->setObjectName("precisionOffsetX");m_y->setObjectName("precisionOffsetY");m_anchor->setObjectName("precisionAnchor");
        for (auto *spin : {m_x,m_y}) { spin->setRange(-5000/m_u,5000/m_u); spin->setSingleStep(1/m_u); }
        form->addRow("Source left",m_x); form->addRow("Source top",m_y);
        m_scale=new QDoubleSpinBox(this);m_scale->setObjectName("precisionScale");m_scale->setDecimals(3);m_scale->setRange(0.001,10000);m_scale->setSuffix(" %");m_scale->setValue(100);form->addRow("Artwork scale",m_scale);
        auto *fit=new QPushButton("Fit within printable area",this);fit->setObjectName("precisionFit");form->addRow(fit);
        connect(fit,&QPushButton::clicked,this,[this]{fitToPage();});
        m_profileNotes=new QLabel(this);m_profileNotes->setWordWrap(true);m_profileNotes->hide();form->addRow(m_profileNotes);
        m_driverDpi=new QLabel(this);form->addRow("Driver logical DPI (X / Y)",m_driverDpi);
        controls->addLayout(form);controls->addStretch();
        m_preview=new PrecisionPreview(scene,this);m_preview->setObjectName("precisionArtworkPreview");body->addWidget(m_preview,2);
        auto *legend=new QLabel("Dashed blue: reported printable area. Red: rejected artwork placement. Preview is not a hardware proof.",this);
        legend->setWordWrap(true); layout->addWidget(legend);
        m_destination=new QLabel(this);m_destination->setTextFormat(Qt::PlainText);m_destination->setWordWrap(true);layout->addWidget(m_destination);
        m_summary=new QLabel(this); m_summary->setWordWrap(true); layout->addWidget(m_summary);
        m_buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,this);
        m_buttons->button(QDialogButtonBox::Ok)->setText("Print");m_buttons->button(QDialogButtonBox::Ok)->setObjectName("precisionPrint");
        layout->addWidget(m_buttons);
        auto *reset=m_buttons->addButton("Reset all",QDialogButtonBox::ResetRole);reset->setObjectName("precisionReset");
        connect(reset,&QPushButton::clicked,this,[this]{m_area->setCurrentIndex(0);m_anchor->setCurrentIndex(0);m_x->setValue(0);m_y->setValue(0);m_scale->setValue(100);m_profileName.clear();m_driverNotes.clear();m_profileNotes->hide();refresh();});
        auto *actions=new QVBoxLayout;controls->insertLayout(0,actions);
        auto *profiles=new QPushButton("Printer profiles…",this);actions->addWidget(profiles);
        connect(profiles,&QPushButton::clicked,this,[this]{
            desktop::ProfileDialog d({m_profileName,area(),placement(),m_driverNotes},m_printer,this);
            if(d.exec()!=QDialog::Accepted)return;
            const auto p=d.selected();m_profileName=p.name;m_driverNotes=p.driverNotes;
            using namespace avryj_printshop;
            m_area->setCurrentIndex(p.area==OutputArea::Canvas?0:1);
            m_anchor->setCurrentIndex(p.placement.anchor==PrintAnchor::CenterPrintable?0:p.placement.anchor==PrintAnchor::TopLeftPrintable?1:2);
            m_x->setValue(p.placement.offsetMm.x()/m_u);m_y->setValue(p.placement.offsetMm.y()/m_u);m_scale->setValue(p.placement.scale*100);
            m_profileNotes->setText("Last applied profile: "+m_profileName+" (placement remains editable)\nDriver reminder: "+m_driverNotes.left(240)+(m_driverNotes.size()>240?"…":""));m_profileNotes->setToolTip(m_driverNotes);m_profileNotes->setTextFormat(Qt::PlainText);m_profileNotes->show();refresh();
        });
        auto *settings=new QPushButton("Printer settings…",this);actions->insertWidget(0,settings);
        settings->setObjectName("precisionPrinterSettings");
        auto *diagnostics=new QPushButton("Printer diagnostics",this);actions->addWidget(diagnostics);
        connect(settings,&QPushButton::clicked,this,[this,choosePrinter,profiles,diagnostics,fit]{
            // Rejection is not proof that a native driver left its configuration intact.
            // Do not query the same engine again until the user confirms a destination.
            m_destinationUnconfirmed=true;
            m_destinationUnconfirmed=!choosePrinter(m_printer,this);
            profiles->setEnabled(!m_destinationUnconfirmed);
            diagnostics->setEnabled(!m_destinationUnconfirmed);
            fit->setEnabled(!m_destinationUnconfirmed);
            refresh(true);
        });
        connect(diagnostics,&QPushButton::clicked,this,[this]{showPrinterDiagnostics(this,m_printer);});
        connect(m_buttons,&QDialogButtonBox::accepted,this,[this]{refresh(true);if(m_buttons->button(QDialogButtonBox::Ok)->isEnabled())accept();});
        connect(m_buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(m_area,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        connect(m_anchor,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        connect(m_x,&QDoubleSpinBox::valueChanged,this,[this]{refresh();});
        connect(m_y,&QDoubleSpinBox::valueChanged,this,[this]{refresh();});
        connect(m_scale,&QDoubleSpinBox::valueChanged,this,[this]{refresh();});
        desktop::disableDialogDefaults(this);
        resize(1000,650); refresh();
    }
    avryj_printshop::OutputArea area() const {
        return m_area->currentIndex()==0 ? avryj_printshop::OutputArea::Canvas : avryj_printshop::OutputArea::Paper;
    }
    avryj_printshop::PrintPlacement placement() const {
        using namespace avryj_printshop;
        return {m_anchor->currentIndex()==0 ? PrintAnchor::CenterPrintable :
                m_anchor->currentIndex()==1 ? PrintAnchor::TopLeftPrintable : PrintAnchor::Custom,
                QPointF(m_x->value()*m_u,m_y->value()*m_u),m_scale->value()/100};
    }
protected:
    void keyPressEvent(QKeyEvent *event) override { if(event->key()==Qt::Key_Return||event->key()==Qt::Key_Enter){event->accept();return;}QDialog::keyPressEvent(event); }
private:
    void fitToPage() {
        using namespace avryj_printshop;
        if(m_destinationUnconfirmed||!m_printer.isValid())return;
        const auto original=Output::sizeMm(m_scene,area()),canvas=m_scene.canvasSizeMm();
        const auto plan=planPrint(m_scene,area(),m_printer.pageLayout(),{});
        if(original.isEmpty()||canvas.isEmpty()||plan.printableMm.isEmpty())return;
        // Center the actual canvas. For full paper also account for asymmetric
        // margins when checking its outer extent. Binary search a fitting scale.
        if(plan.valid()){m_anchor->setCurrentIndex(0);m_scale->setValue(100);return;}
        double lo=0,hi=1;
        for(int i=0;i<40;++i){const double mid=(lo+hi)/2;if(planPrint(m_scene,area(),m_printer.pageLayout(),{PrintAnchor::CenterPrintable,{},mid}).valid())lo=mid;else hi=mid;}
        if(lo<0.00001)return;
        m_anchor->setCurrentIndex(0);m_scale->setValue(std::floor(lo*100000.0+1e-8)/1000.0);refresh();
    }
    void refresh(bool trace=false) {
        using namespace avryj_printshop;
        const bool custom=placement().anchor==PrintAnchor::Custom;
        m_x->setEnabled(custom); m_y->setEnabled(custom);
        auto step=[trace](const QString &label){if(trace)tracePrintStep(label);};
        auto unavailable=[this]{
            m_driverDpi->setText("Unavailable");
            // The last confirmed page is safe value data, not a live driver query.
            // Keep the layout editable while it is explicitly marked unconfirmed.
            m_preview->setPlan(m_lastLayout.isValid()?planPrint(m_scene,area(),m_lastLayout,placement()):PrintPlan{},area());
            m_destination->setText("Printer configuration unavailable or unconfirmed — reopen Printer settings and confirm a destination.");
            m_summary->setText("Artwork placement retained. Printing is disabled until a valid configuration is available.");
            m_buttons->button(QDialogButtonBox::Ok)->setEnabled(false);
        };
        if(m_destinationUnconfirmed){step("Precision preview: settings cancelled; driver queries skipped");unavailable();return;}
        step("Precision preview: checking printer validity");
        if(!m_printer.isValid()){step("Precision preview: invalid printer");unavailable();return;}
        step("Precision preview: reading page layout");
        const auto layout=m_printer.pageLayout();
        if(!layout.isValid()){step("Precision preview: invalid layout");unavailable();return;}
        m_lastLayout=layout;
        step("Precision preview: reading logical DPI");
        const auto dpiX=m_printer.logicalDpiX(),dpiY=m_printer.logicalDpiY();
        if(dpiX<=0||dpiY<=0){step("Precision preview: invalid DPI");unavailable();return;}
        m_driverDpi->setText(QString("%1 / %2 (driver-selected)").arg(dpiX).arg(dpiY));
        step("Precision preview: calculating placement");
        const auto plan=planPrint(m_scene,area(),layout,placement());
        m_preview->setPlan(plan,area());
        const auto canvas=m_scene.canvasSizeMm()*placement().scale;
        const auto source=Output::sizeMm(m_scene,area())*placement().scale;
        m_summary->setText(QString("Driver page: %1\nPrintable: %2\nSource: %3\nCanvas: %4 (%5% application scale)\n%6")
            .arg(desktop::sizeText(plan.pageMm.size(),m_unit),desktop::sizeText(plan.printableMm.size(),m_unit),
                 desktop::sizeText(source,m_unit),desktop::sizeText(canvas,m_unit),QString::number(placement().scale*100,'f',3),
                 plan.valid() ? QString("Canvas origin: %1, %2 %3").arg(plan.artworkMm.x()/m_u,0,'f',3).arg(plan.artworkMm.y()/m_u,0,'f',3).arg(m_unit) : plan.error));
        step("Precision preview: checking destination");
        m_destination->setText(desktop::destinationText(m_printer));
        m_buttons->button(QDialogButtonBox::Ok)->setEnabled(plan.valid() && desktop::printerReady(m_printer));
        step("Precision preview: refresh completed");
    }
    const avryj_printshop::PmwScene &m_scene;
    QPrinter &m_printer;
    bool m_destinationUnconfirmed=false;
    QPageLayout m_lastLayout;
    QString m_unit=desktop::unitPreference();
    double m_u=desktop::mmPerUnit(m_unit);
    QString m_profileName,m_driverNotes;
    QLabel *m_profileNotes,*m_driverDpi;
    QComboBox *m_area, *m_anchor;
    QDoubleSpinBox *m_x, *m_y, *m_scale;
    PrecisionPreview *m_preview;
    QLabel *m_summary,*m_destination;
    QDialogButtonBox *m_buttons;
};
