#pragma once
#include <avryj-printshop/output.h>
#include <QPageLayout>
namespace avryj_printshop {
struct SheetItem {
    QString name;
    PmwScene scene;
    QRectF rectMm; // canvas at intentional destination size, from physical paper origin
};
inline constexpr int SheetItemLimit=128;
QRectF sheetPrintable(const QPageLayout &);
QString validateSheet(const QList<SheetItem> &,const QRectF &printable,bool allowClipping);
// Preserve current sizes unless explicitly fitting; fit uses one common factor <=1.
bool arrangeSheet(QList<SheetItem> &,const QRectF &printable,double gapMm,bool fit);
QList<QRectF> fillSheet(QSizeF,const QRectF &printable,double gapMm);
void paintSheet(QPainter &,const QList<SheetItem> &,const QRectF &printable,double sx,double sy);
void printSheet(QPrinter &,const QList<SheetItem> &,bool allowClipping,bool allowApproximate);
}
