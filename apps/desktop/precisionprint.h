#pragma once

#include <avryj-printshop/printlayout.h>
#include "diagnosticlog.h"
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
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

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
        : QWidget(parent), m_scene(scene) { setMinimumSize(250,300); }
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
        if (m_plan.valid()) avryj_printshop::paintPlaced(p,m_scene,m_area,m_plan,s,s);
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
    PrecisionPrintDialog(const avryj_printshop::PmwScene &scene, const QPrinter &printer, QWidget *parent)
        : QDialog(parent), m_scene(scene), m_printer(printer)
    {
        setWindowTitle("Precision print — actual size");
        auto *layout=new QVBoxLayout(this);
        auto *intro=new QLabel("Use the paper and media settings selected in the printer dialog. "
                               "Avryj Printshop never fits or stretches the artwork. Turn off any scaling or borderless expansion in the driver.",this);
        intro->setWordWrap(true); layout->addWidget(intro);
        auto *form=new QFormLayout;
        m_area=new QComboBox(this); m_area->addItems({"Artwork canvas (no document margins)","Full document paper"});
        form->addRow("Source",m_area);
        m_anchor=new QComboBox(this); m_anchor->addItems({"Center in printable area","Top left of printable area","Custom offset from paper edge"});
        form->addRow("Placement",m_anchor);
        m_x=new QDoubleSpinBox(this); m_y=new QDoubleSpinBox(this);
        for (auto *spin : {m_x,m_y}) { spin->setRange(-5000,5000); spin->setDecimals(3); spin->setSingleStep(1); spin->setSuffix(" mm"); }
        form->addRow("Source left",m_x); form->addRow("Source top",m_y);
        form->addRow("Driver logical DPI (X / Y)",new QLabel(QString("%1 / %2 (driver-selected)").arg(printer.logicalDpiX()).arg(printer.logicalDpiY()),this));
        layout->addLayout(form);
        m_preview=new PrecisionPreview(scene,this); layout->addWidget(m_preview,1);
        auto *legend=new QLabel("Dashed blue: reported printable area. Red: rejected artwork placement. Preview is not a hardware proof.",this);
        legend->setWordWrap(true); layout->addWidget(legend);
        m_summary=new QLabel(this); m_summary->setWordWrap(true); layout->addWidget(m_summary);
        m_buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,this);
        m_buttons->button(QDialogButtonBox::Ok)->setText("Print at actual size");
        auto *reset=m_buttons->addButton("Reset all",QDialogButtonBox::ResetRole);
        connect(reset,&QPushButton::clicked,this,[this]{m_area->setCurrentIndex(0);m_anchor->setCurrentIndex(0);m_x->setValue(0);m_y->setValue(0);refresh();});
        auto *diagnostics=m_buttons->addButton("Printer diagnostics",QDialogButtonBox::ActionRole);
        connect(diagnostics,&QPushButton::clicked,this,[this]{showPrinterDiagnostics(this,m_printer);});
        connect(m_buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);
        connect(m_buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(m_area,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        connect(m_anchor,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        connect(m_x,&QDoubleSpinBox::valueChanged,this,[this]{refresh();});
        connect(m_y,&QDoubleSpinBox::valueChanged,this,[this]{refresh();});
        resize(570,660); refresh();
    }
    avryj_printshop::OutputArea area() const {
        return m_area->currentIndex()==0 ? avryj_printshop::OutputArea::Canvas : avryj_printshop::OutputArea::Paper;
    }
    avryj_printshop::PrintPlacement placement() const {
        using namespace avryj_printshop;
        return {m_anchor->currentIndex()==0 ? PrintAnchor::CenterPrintable :
                m_anchor->currentIndex()==1 ? PrintAnchor::TopLeftPrintable : PrintAnchor::Custom,
                QPointF(m_x->value(),m_y->value())};
    }
private:
    void refresh() {
        using namespace avryj_printshop;
        const bool custom=placement().anchor==PrintAnchor::Custom;
        m_x->setEnabled(custom); m_y->setEnabled(custom);
        const auto plan=planPrint(m_scene,area(),m_printer.pageLayout(),placement());
        m_preview->setPlan(plan,area());
        const auto canvas=m_scene.canvasSizeMm();
        const auto source=Output::sizeMm(m_scene,area());
        m_summary->setText(QString("Driver page: %1 × %2 mm\nPrintable: %3 × %4 mm\nSource: %5 × %6 mm\nCanvas: %7 × %8 mm (100% application scale)\n%9")
            .arg(plan.pageMm.width(),0,'f',2).arg(plan.pageMm.height(),0,'f',2)
            .arg(plan.printableMm.width(),0,'f',2).arg(plan.printableMm.height(),0,'f',2)
            .arg(source.width(),0,'f',2).arg(source.height(),0,'f',2)
            .arg(canvas.width(),0,'f',2).arg(canvas.height(),0,'f',2)
            .arg(plan.valid() ? QString("Canvas origin: %1, %2 mm").arg(plan.artworkMm.x(),0,'f',3).arg(plan.artworkMm.y(),0,'f',3) : plan.error));
        m_buttons->button(QDialogButtonBox::Ok)->setEnabled(plan.valid());
    }
    const avryj_printshop::PmwScene &m_scene;
    const QPrinter &m_printer;
    QComboBox *m_area, *m_anchor;
    QDoubleSpinBox *m_x, *m_y;
    PrecisionPreview *m_preview;
    QLabel *m_summary;
    QDialogButtonBox *m_buttons;
};
