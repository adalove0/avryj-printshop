#pragma once
#include "workflowdialogs.h"
#include "diagnosticlog.h"
#include "printersetup.h"
#include <avryj-printshop/sheet.h>
#include <QMouseEvent>
#include <QPainter>
#include <QPrinter>
#include <QSet>
#include <functional>
#include <algorithm>

namespace desktop {
class SheetPreview:public QWidget {
public:
    SheetPreview(QList<SheetItem> &items,const QRectF &page,const QRectF &printable,QWidget *parent):QWidget(parent),m_items(items),m_page(page),m_printable(printable){setMinimumSize(360,380);}
    void setPage(const QRectF &page,const QRectF &printable){m_page=page;m_printable=printable;update();}
    int selected=-1;double snapMm=0,gridMm=0;std::function<void(int)> select;std::function<void()> moved;
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.fillRect(rect(),QColor(65,65,70));if(m_page.isEmpty()||m_printable.isEmpty())return;const auto s=scale();if(s<=0)return;
        p.translate(origin());p.fillRect(QRectF(0,0,m_page.width()*s,m_page.height()*s),Qt::white);
        paintSheet(p,m_items,m_printable,s,s);
        if(gridMm>0){
            // Decimate very dense lines for readability; snapping remains exact.
            const double step=gridMm*std::max(1.0,std::ceil(4.0/(gridMm*s)));
            p.save();p.setClipRect(scaled(m_page));p.setPen(QPen(QColor(80,100,120,130),1,Qt::DotLine));
            for(double x=0;x<m_page.width();x+=step)p.drawLine(QPointF(x*s,0),QPointF(x*s,m_page.height()*s));
            for(double y=0;y<m_page.height();y+=step)p.drawLine(QPointF(0,y*s),QPointF(m_page.width()*s,y*s));p.restore();
        }
        p.setPen(QPen(QColor(30,130,180),1,Qt::DashLine));p.drawRect(scaled(m_printable));
        // Clipped artwork remains visible as a red outline, so a completely
        // off-sheet item is not mistaken for a missing file.
        p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(190,45,50),2,Qt::DashLine));
        for(const auto &item:m_items)if(!m_printable.contains(item.rectMm))p.drawRect(scaled(item.rectMm));
        if(selected>=0&&selected<m_items.size()){p.setPen(QPen(Qt::darkMagenta,2));p.setBrush(Qt::NoBrush);p.drawRect(scaled(m_items[selected].rectMm));}
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()!=Qt::LeftButton||scale()<=0)return;const auto point=(e->position()-origin())/scale();
        for(int i=int(m_items.size())-1;i>=0;--i)if(m_items[i].rectMm.contains(point)){selected=i;drag=point-m_items[i].rectMm.topLeft();dragging=true;if(select)select(i);update();return;}
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(!dragging||selected<0||selected>=m_items.size()||scale()<=0)return;auto p=(e->position()-origin())/scale()-drag;
        if(snapMm>0)p={std::round(p.x()/snapMm)*snapMm,std::round(p.y()/snapMm)*snapMm};
        m_items[selected].rectMm.moveTopLeft(p);if(moved)moved();update();
    }
    void mouseReleaseEvent(QMouseEvent *) override {dragging=false;}
private:
    double scale()const{return m_page.isEmpty()?0:std::min((width()-24.0)/m_page.width(),(height()-24.0)/m_page.height());}
    QPointF origin()const{return {(width()-m_page.width()*scale())/2,(height()-m_page.height()*scale())/2};}
    QRectF scaled(QRectF r)const{const auto s=scale();return {r.x()*s,r.y()*s,r.width()*s,r.height()*s};}
    QList<SheetItem> &m_items;QRectF m_page,m_printable;QPointF drag;bool dragging=false;
};
class SheetDialog:public QDialog {
public:
    SheetDialog(const Artwork &first,QPrinter &printer,const QString &directory,QWidget *parent):QDialog(parent),m_printer(printer),dir(directory),unit(unitPreference()),u(mmPerUnit(unit)),printable(sheetPrintable(printer.pageLayout())) {
        setWindowTitle("Multi-item precision sheet");auto *root=new QVBoxLayout(this);auto *top=new QHBoxLayout;root->addLayout(top);
        auto button=[this](QLayout *l,const QString &label,auto action){auto *b=new QPushButton(label,this);l->addWidget(b);connect(b,&QPushButton::clicked,this,action);return b;};
        auto *middle=new QHBoxLayout;root->addLayout(middle,1);auto *side=new QVBoxLayout;middle->addLayout(side,1);
        list=new QListWidget(this);side->addWidget(list,1);
        auto *f=new QFormLayout;w=dimension(this,unit);h=dimension(this,unit);x=dimension(this,unit);y=dimension(this,unit);for(auto *s:{x,y})s->setRange(-5000/u,5000/u);
        f->addRow("Width",w);f->addRow("Height",h);
        sx=new QDoubleSpinBox(this);sy=new QDoubleSpinBox(this);for(auto *s:{sx,sy}){s->setDecimals(6);s->setSuffix(" %");s->setSingleStep(5);s->setRange(0.000001,500000000);}
        w->setObjectName("sheetWidth");h->setObjectName("sheetHeight");sx->setObjectName("sheetScaleX");sy->setObjectName("sheetScaleY");
        f->addRow("Horizontal scale",sx);f->addRow("Vertical scale",sy);f->addRow("Left",x);f->addRow("Top",y);
        lock=new QCheckBox("Lock aspect ratio",this);lock->setChecked(true);lock->setObjectName("sheetAspectLock");f->addRow(lock);
        gap=new QDoubleSpinBox(this);gap->setRange(0,100/u);gap->setDecimals(3);gap->setValue(3/u);gap->setSuffix(" "+unit);f->addRow("Gap",gap);
        snap=new QCheckBox("Snap drag to grid",this);showGrid=new QCheckBox("Show gridlines",this);showGrid->setObjectName("sheetShowGrid");auto *gridOptions=new QWidget(this);auto *gridRow=new QHBoxLayout(gridOptions);gridRow->setContentsMargins(0,0,0,0);gridRow->addWidget(snap);gridRow->addWidget(showGrid);f->addRow(gridOptions);grid=new QDoubleSpinBox(this);grid->setDecimals(4);grid->setRange(0.01/u,100/u);grid->setValue(1/u);grid->setSuffix(" "+unit);grid->setEnabled(false);grid->setObjectName("sheetGridSpacing");snap->setObjectName("sheetSnap");f->addRow("Grid spacing",grid);clip=new QCheckBox("Allow clipping outside printable area",this);f->addRow(clip);side->addLayout(f);
        const auto page=printer.pageLayout().fullRect(QPageLayout::Millimeter);view=new SheetPreview(items,page,printable,this);middle->addWidget(view,2);
        view->setObjectName("sheetArtworkPreview");
        summary=new QLabel(this);summary->setTextFormat(Qt::PlainText);summary->setWordWrap(true);root->addWidget(summary);
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,this);go=buttons->addButton("Print sheet",QDialogButtonBox::AcceptRole);go->setObjectName("sheetPrint");auto *reset=buttons->addButton("Reset all",QDialogButtonBox::ResetRole);reset->setObjectName("sheetReset");root->addWidget(buttons);
        auto *printerSettings=button(top,"Printer settings…",[this]{
            choosePrintDestination(m_printer,this);
            printable=sheetPrintable(m_printer.pageLayout());
            view->setPage(m_printer.pageLayout().fullRect(QPageLayout::Millimeter),printable);sync();
        });printerSettings->setObjectName("sheetPrinterSettings");
        button(top,"Add item…",[this]{addFiles();});button(top,"Duplicate",[this]{const int i=list->currentRow();if(i>=0&&items.size()<SheetItemLimit){auto c=items[i];c.rectMm.translate(gap->value()*u,gap->value()*u);items.append(c);rebuild(int(items.size())-1);}});
        button(top,"Remove",[this]{const int i=list->currentRow();if(i>=0){items.removeAt(i);rebuild(std::min(i,int(items.size())-1));}});
        button(top,"Original sizes",[this]{for(auto &item:items)item.rectMm.setSize(item.scene.canvasSizeMm());sync();});
        auto *arrange=new QHBoxLayout;root->insertLayout(1,arrange);button(arrange,"Arrange at current sizes",[this]{arrangeItems(false);});button(arrange,"Fit all (shrink)",[this]{arrangeItems(true);});button(arrange,"Fill with selected copies",[this]{fill();});
        connect(list,&QListWidget::currentRowChanged,this,[this](int row){view->selected=row;sync();});view->select=[this](int row){list->setCurrentRow(row);};view->moved=[this]{sync();};
        auto updateGrid=[this]{grid->setEnabled(snap->isChecked()||showGrid->isChecked());view->snapMm=snap->isChecked()?grid->value()*u:0;view->gridMm=showGrid->isChecked()?grid->value()*u:0;view->update();};
        connect(snap,&QCheckBox::toggled,this,updateGrid);connect(showGrid,&QCheckBox::toggled,this,updateGrid);connect(grid,&QDoubleSpinBox::valueChanged,this,updateGrid);connect(gap,&QDoubleSpinBox::valueChanged,this,[this]{sync();});connect(clip,&QCheckBox::toggled,this,[this]{sync();});
        connect(w,&QDoubleSpinBox::valueChanged,this,[this]{resizeItem(true,false);});connect(h,&QDoubleSpinBox::valueChanged,this,[this]{resizeItem(false,false);});
        connect(sx,&QDoubleSpinBox::valueChanged,this,[this]{resizeItem(true,true);});connect(sy,&QDoubleSpinBox::valueChanged,this,[this]{resizeItem(false,true);});
        connect(x,&QDoubleSpinBox::valueChanged,this,[this]{moveItem();});connect(y,&QDoubleSpinBox::valueChanged,this,[this]{moveItem();});
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);connect(go,&QPushButton::clicked,this,[this]{submit();});
        if(!first.scene.canvasSizeMm().isEmpty())add(first);original=items;
        connect(reset,&QPushButton::clicked,this,[this]{items=original;gap->setValue(3/u);grid->setValue(1/u);lock->setChecked(true);clip->setChecked(false);snap->setChecked(false);showGrid->setChecked(false);rebuild(items.isEmpty()?-1:0);});
        rebuild(items.isEmpty()?-1:0);disableDialogDefaults(this);resize(1050,680);
    }
protected:
    void keyPressEvent(QKeyEvent *event) override {if(event->key()==Qt::Key_Return||event->key()==Qt::Key_Enter){event->accept();return;}QDialog::keyPressEvent(event);}
private:
    void add(const Artwork &a){SheetItem i;i.name=a.path.isEmpty()?(a.scene.canvasSizeMm()==QSizeF(25.4,25.4)?"Movable 1-inch square":"Calibration canvas (includes whitespace)"):QFileInfo(a.path).fileName();i.scene=a.scene;i.rectMm=QRectF(printable.topLeft(),a.scene.canvasSizeMm());items.append(i);}
    void addFiles(){for(const auto &p:QFileDialog::getOpenFileNames(this,"Add artwork",dir,Artwork::openFilter())){if(items.size()>=SheetItemLimit){QMessageBox::warning(this,"Sheet","128 item limit reached.");break;}try{auto a=Artwork::load(p);if(!confirmSize(a,this))continue;
            QSet<qint64> seen;qint64 bytes=0;auto count=[&](const PmwScene &scene){for(const auto &o:scene.objects)if(!o.image.isNull()&&!seen.contains(o.image.cacheKey())){seen.insert(o.image.cacheKey());bytes+=o.image.sizeInBytes();}};for(const auto &i:items)count(i.scene);for(const auto &i:original)count(i.scene);count(a.scene);if(bytes>512LL*1024*1024)throw std::runtime_error("Sheet decoded raster budget exceeded (512 MiB)");add(a);dir=QFileInfo(p).absolutePath();}catch(const std::exception &e){QMessageBox::warning(this,"Cannot add artwork",QString::fromUtf8(e.what()));}}rebuild(int(items.size())-1);}
    void rebuild(int index){QSignalBlocker b(list);list->clear();for(const auto &i:items)list->addItem(i.name);list->setCurrentRow(index);view->selected=index;sync();}
    void sync(){const int i=list->currentRow();const bool valid=i>=0&&i<items.size();for(auto *s:{w,h,x,y,sx,sy})s->setEnabled(valid);
        if(valid){QSignalBlocker a(w),b(h),c(x),d(y),e(sx),f(sy);const auto r=items[i].rectMm;const auto orig=items[i].scene.canvasSizeMm();w->setValue(r.width()/u);h->setValue(r.height()/u);x->setValue(r.x()/u);y->setValue(r.y()/u);sx->setValue(100*r.width()/orig.width());sy->setValue(100*r.height()/orig.height());}
        const auto err=validateSheet(items,printable,clip->isChecked());const auto strict=validateSheet(items,printable,false);QString text=QString("%1 item(s) | printable %2. Canvas only; white backgrounds; later items paint over earlier items.").arg(items.size()).arg(sizeText(printable.size(),unit));
        if(valid){const auto count=fillSheet(items[i].rectMm.size(),printable,gap->value()*u).size();text+=QString("\nSelected item: %1 copies fit at current size and gap (0 if none or over 128).").arg(count);}
        if(!err.isEmpty())text+="\n"+err;else if(!strict.isEmpty())text+="\nClipping explicitly allowed; artwork outside the printable area will not print.";
        summary->setText(destinationText(m_printer)+"\n"+text);go->setEnabled(err.isEmpty()&&printerReady(m_printer));view->update();}
    void resizeItem(bool horizontal,bool percent){
        const int i=list->currentRow();if(i<0||i>=items.size())return;
        auto &item=items[i];const auto orig=item.scene.canvasSizeMm();
        double ww=item.rectMm.width(),hh=item.rectMm.height();
        if(horizontal)ww=percent?orig.width()*sx->value()/100:w->value()*u;
        else hh=percent?orig.height()*sy->value()/100:h->value()*u;
        if(lock->isChecked()){
            // Clamp the shared scale so both dimensions remain within supported bounds.
            const double low=std::max(0.001/orig.width(),0.001/orig.height());
            const double high=std::min(5000/orig.width(),5000/orig.height());
            if(low>high){sync();return;}
            const double factor=std::clamp(horizontal?ww/orig.width():hh/orig.height(),low,high);
            ww=orig.width()*factor;hh=orig.height()*factor;
        }else{ww=std::clamp(ww,0.001,5000.0);hh=std::clamp(hh,0.001,5000.0);}
        item.rectMm.setSize({ww,hh});sync();
    }
    void moveItem(){const int i=list->currentRow();if(i<0||i>=items.size())return;items[i].rectMm.moveTopLeft({x->value()*u,y->value()*u});sync();}
    void arrangeItems(bool fit){if(!arrangeSheet(items,printable,gap->value()*u,fit))QMessageBox::information(this,"Arrange sheet","Cannot arrange all items with these sizes and gap. Use Fit all, reduce the gap or choose larger paper.");sync();}
    void fill(){const int index=list->currentRow();if(index<0||index>=items.size())return;const auto selected=items[index];const auto positions=fillSheet(selected.rectMm.size(),printable,gap->value()*u);if(positions.isEmpty()){QMessageBox::information(this,"Fill sheet","No valid grid or more than 128 copies.");return;}if(QMessageBox::question(this,"Fill sheet",QString("Replace this temporary layout with %1 copies of the selected item? Source files are unchanged.").arg(positions.size()))!=QMessageBox::Yes)return;items.clear();for(const auto &r:positions){auto i=selected;i.rectMm=r;items.append(i);}rebuild(0);}
    void submit(){if(!printerReady(m_printer))return;QStringList warnings;for(const auto &i:items)warnings<<Output::warnings(i.scene);warnings.removeDuplicates();bool allow=warnings.isEmpty();if(!allow)allow=QMessageBox::warning(this,"Approximate rendering",warnings.join("\n")+"\n\nPrint anyway?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)==QMessageBox::Yes;if(!allow)return;
        try{m_printer.setDocName("Avryj Printshop - multi-item sheet");printSheet(m_printer,items,clip->isChecked(),allow);logPrintEvent(desktop::submissionText(m_printer)+" | "+desktop::destinationText(m_printer)+" | Qt state: "+desktop::printerStateText(m_printer));accept();}catch(const std::exception &e){logPrintEvent("Sheet print failed: "+QString::fromUtf8(e.what()));QMessageBox::critical(this,"Print failed",QString::fromUtf8(e.what()));}}
    QPrinter &m_printer;QString dir,unit;double u;QRectF printable;QList<SheetItem> items,original;QListWidget *list;QDoubleSpinBox *w,*h,*x,*y,*gap,*sx,*sy,*grid;QCheckBox *lock,*snap,*clip,*showGrid;SheetPreview *view;QLabel *summary;QPushButton *go;
};
}
