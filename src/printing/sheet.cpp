#include <avryj-printshop/sheet.h>
#include <QPainter>
#include <QPrinter>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace avryj_printshop {
namespace {
bool finite(const QRectF &r) {return std::isfinite(r.x())&&std::isfinite(r.y())&&std::isfinite(r.width())&&std::isfinite(r.height())&&r.width()>0&&r.height()>0;}
bool gapValid(double gap) {return std::isfinite(gap)&&gap>=0;}
}
QRectF sheetPrintable(const QPageLayout &page) {
    auto p=page;p.setUnits(QPageLayout::Millimeter);const auto m=p.margins(),min=p.minimumMargins();
    return p.fullRect().marginsRemoved(QMarginsF(std::max(m.left(),min.left()),std::max(m.top(),min.top()),std::max(m.right(),min.right()),std::max(m.bottom(),min.bottom()))).intersected(p.fullRect());
}
QString validateSheet(const QList<SheetItem> &items,const QRectF &printable,bool allowClipping) {
    if(!finite(printable)||items.isEmpty()||items.size()>SheetItemLimit)return "Empty sheet or invalid printable area/item count.";
    bool visible=false;
    for(const auto &i:items) {
        if(!finite(i.rectMm)||!finite(QRectF(QPointF(),i.scene.canvasSizeMm())))return "Invalid artwork dimensions or placement.";
        if(!allowClipping&&!printable.adjusted(-1e-7,-1e-7,1e-7,1e-7).contains(i.rectMm))return "An item extends outside the printable area. Move, resize or explicitly permit clipping.";
        visible|=printable.intersects(i.rectMm);
    }
    return visible?QString():QString("No artwork intersects the printable area.");
}
bool arrangeSheet(QList<SheetItem> &items,const QRectF &r,double gap,bool fit) {
    if(items.isEmpty()||items.size()>SheetItemLimit||!finite(r)||!gapValid(gap))return false;
    const int n=int(items.size());double maxW=0,maxH=0;
    for(const auto &i:items){if(!finite(i.rectMm))return false;maxW=std::max(maxW,i.rectMm.width());maxH=std::max(maxH,i.rectMm.height());}
    if(!fit) {
        auto candidate=items;double x=r.left(),y=r.top(),rowH=0;
        for(auto &item:candidate){const auto sz=item.rectMm.size();if(x+sz.width()>r.right()+1e-7){x=r.left();y+=rowH+gap;rowH=0;}item.rectMm.moveTopLeft({x,y});if(!r.adjusted(-1e-7,-1e-7,1e-7,1e-7).contains(item.rectMm))return false;x+=sz.width()+gap;rowH=std::max(rowH,sz.height());}
        items=std::move(candidate);return true;
    }
    // Conservative equal-cell search. Not optimal bin-packing, but deterministic.
    double best=0;int columns=0;
    for(int c=1;c<=n;++c){const int rows=(n+c-1)/c;const double w=(r.width()-(c-1)*gap)/c,h=(r.height()-(rows-1)*gap)/rows;const double factor=std::min({1.0,w/maxW,h/maxH});if(factor>best){best=factor;columns=c;}}
    if(best<=0||!columns)return false;
    for(int i=0;i<n;++i){auto &item=items[i];const auto sz=item.rectMm.size()*best;item.rectMm=QRectF(QPointF(r.left()+(i%columns)*(maxW*best+gap),r.top()+(i/columns)*(maxH*best+gap)),sz);}
    return true;
}
QList<QRectF> fillSheet(QSizeF size,const QRectF &r,double gap) {
    if(!finite(r)||!finite(QRectF(QPointF(),size))||!gapValid(gap))return {};
    const auto cols=std::floor((r.width()+gap)/(size.width()+gap)+1e-9),rows=std::floor((r.height()+gap)/(size.height()+gap)+1e-9);
    if(cols<1||rows<1||cols*rows>SheetItemLimit)return {};
    QList<QRectF> result;for(int y=0;y<int(rows);++y)for(int x=0;x<int(cols);++x)result.append(QRectF(QPointF(r.x()+x*(size.width()+gap),r.y()+y*(size.height()+gap)),size));return result;
}
void paintSheet(QPainter &p,const QList<SheetItem> &items,const QRectF &r,double sx,double sy) {
    if(!p.isActive()||!finite(r)||!std::isfinite(sx)||!std::isfinite(sy)||sx<=0||sy<=0)throw std::runtime_error("Invalid sheet painter");
    p.save();p.setClipRect(QRectF(r.x()*sx,r.y()*sy,r.width()*sx,r.height()*sy),Qt::IntersectClip);
    for(const auto &item:items){const auto size=item.scene.canvasSizeMm();if(!finite(item.rectMm)||!finite(QRectF(QPointF(),size)))continue;
        p.save();p.translate(item.rectMm.x()*sx,item.rectMm.y()*sy);Output::paint(p,item.scene,OutputArea::Canvas,sx*item.rectMm.width()/size.width(),sy*item.rectMm.height()/size.height());p.restore();}
    p.restore();
}
void printSheet(QPrinter &printer,const QList<SheetItem> &items,bool allowClipping,bool allowApproximate) {
    const auto r=sheetPrintable(printer.pageLayout());const auto error=validateSheet(items,r,allowClipping);if(!error.isEmpty())throw std::runtime_error(error.toStdString());
    if(!allowApproximate)for(const auto &item:items){const auto warnings=Output::warnings(item.scene);if(!warnings.isEmpty())throw std::runtime_error(warnings.join("; ").toStdString());}
    printer.setFullPage(true);QPainter p(&printer);if(!p.isActive())throw std::runtime_error("Cannot start sheet print job");
    paintSheet(p,items,r,printer.logicalDpiX()/25.4,printer.logicalDpiY()/25.4);if(!p.end())throw std::runtime_error("Cannot finalize sheet print job");
    if(printer.printerState()==QPrinter::Error||printer.printerState()==QPrinter::Aborted)
        throw std::runtime_error("Print engine reported an error or abort; inspect the operating system print queue before retrying");
}
}
