#pragma once
#include "diagnosticlog.h"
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
    tracePrintStep("Printer settings: constructing dialog");
    bool accepted=false;
    {
        QPrintDialog dialog(&printer,parent);
        dialog.setWindowTitle("Printer and paper settings — return to preview");
        tracePrintStep("Printer settings: entering dialog");
        accepted=dialog.exec()==QDialog::Accepted;
        tracePrintStep(accepted?"Printer settings: dialog accepted":"Printer settings: dialog cancelled");
    }
    tracePrintStep("Printer settings: dialog destroyed");
    return accepted;
}
inline QString destinationText(const QPrinter &printer) {
    if (!printerReady(printer)) return "No print destination selected — choose Printer settings… to print. Preview only.";
    if (printer.outputFormat()==QPrinter::PdfFormat) return "PDF destination: "+printer.outputFileName();
    return "Printer: "+printer.printerName();
}
inline QString printerStateText(const QPrinter &printer) {
    switch(printer.printerState()){
        case QPrinter::Idle:return "idle";
        case QPrinter::Active:return "active";
        case QPrinter::Aborted:return "aborted";
        case QPrinter::Error:return "error";
    }
    return "unknown";
}
inline QString submissionText(const QPrinter &printer) {
    if(printer.outputFormat()==QPrinter::PdfFormat)return "PDF output finalized: "+printer.outputFileName();
    return "Sent to print system (physical printing not confirmed): "+printer.printerName();
}
}
