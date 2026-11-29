#pragma once
#include <QPrinter>
#include <QPrintDialog>
#include <QPageSize>
#include <QWidget>

namespace desktop {
// A PDF-backed QPrinter may exist even when no physical printer is installed.
// Allow planning in that case, but never submit without a real destination.
inline bool printerReady(const QPrinter &printer) {
    return printer.isValid() && (printer.outputFormat()==QPrinter::PdfFormat
        ? !printer.outputFileName().trimmed().isEmpty()
        : !printer.printerName().trimmed().isEmpty());
}
inline void ensurePreviewPage(QPrinter &printer) {
    if (!printer.pageLayout().isValid()) {
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setPageSize(QPageSize(QPageSize::Letter));
    }
}
inline bool choosePrintDestination(QPrinter &printer,QWidget *parent) {
    QPrintDialog dialog(&printer,parent);
    dialog.setWindowTitle("Printer and paper settings — return to preview");
    return dialog.exec()==QDialog::Accepted;
}
inline QString destinationText(const QPrinter &printer) {
    if (!printerReady(printer)) return "No print destination selected — choose Printer settings… to print. Preview only.";
    if (printer.outputFormat()==QPrinter::PdfFormat) return "PDF destination: "+printer.outputFileName();
    return "Printer: "+printer.printerName();
}
}
