#include "previewwidget.h"
#include "updatecheck.h"
#include "precisionprint.h"

#include <avryj-printshop/pmwreader.h>
#include <avryj-printshop/pmwscenereader.h>

#include <QApplication>
#include <QMainWindow>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <QKeySequence>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QInputDialog>
#include <QPrintDialog>
#include <QPrinter>
#include <QPrinterInfo>
#include <QPageSize>
#include <QPageLayout>
#include <avryj-printshop/output.h>

#include <exception>
#include <utility>

class MainWindow : public QMainWindow
{
public:
    MainWindow()
    {
        m_preview = new PreviewWidget(this);

        setCentralWidget(m_preview);

        setWindowTitle("avryj-printshop");

        setAcceptDrops(true);

        resize(1000, 800);

        m_updates = new UpdateCheck(this, statusBar());
        createMenus();
        QTimer::singleShot(0, m_updates, [this] { m_updates->check(); });

        statusBar()->showMessage("Ready");
    }

    void openDocument(const QString &path)
    {
        try
        {
            const auto document =
                avryj_printshop::PmwReader::read(path);

            auto scene =
                avryj_printshop::PmwSceneReader::read(
                    document
                );

            const auto status = QString(
                "%1 x %2 mm paper | %3 objects | %4 warnings"
            )
                .arg(scene.paperSizeMm.width(),0,'f',2)
                .arg(scene.paperSizeMm.height(),0,'f',2)
                .arg(scene.objects.size())
                .arg(avryj_printshop::Output::warnings(scene).size());

            m_preview->setScene(
                std::move(scene));

            setWindowTitle(
                QString("avryj-printshop - %1")
                    .arg(QFileInfo(path).fileName())
            );

            statusBar()->showMessage(status);
        }
        catch (const std::exception &error)
        {
            QMessageBox::critical(
                this,
                "Cannot open document",
                QString::fromUtf8(error.what())
            );
        }
    }

protected:
    void dragEnterEvent(
        QDragEnterEvent *event) override
    {
        const auto urls =
            event->mimeData()->urls();

        if (urls.size() == 1 &&
            urls.first().isLocalFile())
        {
            event->acceptProposedAction();
        }
    }

    void dropEvent(QDropEvent *event) override
    {
        const auto urls =
            event->mimeData()->urls();

        if (urls.size() != 1 ||
            !urls.first().isLocalFile())
        {
            return;
        }

        openDocument(
            urls.first().toLocalFile()
        );

        event->acceptProposedAction();
    }

private:
    bool approveOutput(const avryj_printshop::PmwScene &scene, avryj_printshop::OutputOptions &options)
    {
        const auto issues = avryj_printshop::Output::warnings(scene);
        if (issues.isEmpty()) return true;
        options.allowApproximate = QMessageBox::warning(this,"Approximate output",
            "The following issues may change the artwork:\n\n" + issues.join("\n") +
            "\n\nContinue anyway?",QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel) == QMessageBox::Yes;
        return options.allowApproximate;
    }

    void exportDocument()
    {
        using namespace avryj_printshop;
        const auto *scene = m_preview->scene();
        if (!scene) return;
        OutputOptions options;
        bool ok = false;
        const auto area = QInputDialog::getItem(this,"Export area","Area",{"Full paper","Artwork canvas"},0,false,&ok);
        if (!ok) return;
        options.area = area == "Full paper" ? OutputArea::Paper : OutputArea::Canvas;
        options.dpi = QInputDialog::getInt(this,"Export DPI","DPI (SVG remains vector)",300,1,9600,1,&ok);
        if (!ok || !approveOutput(*scene,options)) return;
        QString filter;
        auto path = QFileDialog::getSaveFileName(this,"Export document",QString(),"PDF (*.pdf);;PNG (*.png);;SVG (*.svg)",&filter);
        if (path.isEmpty()) return;
        if (QFileInfo(path).suffix().isEmpty())
            path += filter.startsWith("PNG") ? ".png" : filter.startsWith("SVG") ? ".svg" : ".pdf";
        try {
            Output::save(path,*scene,options);
            statusBar()->showMessage("Exported: " + path);
        } catch (const std::exception &e) {
            QMessageBox::critical(this,"Export failed",QString::fromUtf8(e.what()));
        }
    }

    void printDocument(bool precision = false)
    {
        using namespace avryj_printshop;
        const auto *scene = m_preview->scene();
        if (!scene) return;
        OutputOptions options;
        if (!approveOutput(*scene,options)) return;
        QPrinter printer(QPrinter::HighResolution);
        auto paper = scene->paperSizeMm;
        const auto orientation = paper.width() > paper.height() ? QPageLayout::Landscape : QPageLayout::Portrait;
        if (orientation == QPageLayout::Landscape) paper.transpose();
        if (!precision) {
            printer.setPageSize(QPageSize(paper,QPageSize::Millimeter,QString(),QPageSize::ExactMatch));
            printer.setPageOrientation(orientation);
        }
        QPrintDialog dialog(&printer,this);
        if (dialog.exec() != QDialog::Accepted) return;
        try {
            if (precision) {
                PrecisionPrintDialog placement(*scene,printer,this);
                if (placement.exec() != QDialog::Accepted) return;
                options.area = placement.area();
                printPlaced(printer,*scene,options,placement.placement());
            } else {
                Output::print(printer,*scene,options);
            }
            statusBar()->showMessage("Print job submitted");
        } catch (const std::exception &e) {
            QMessageBox::critical(this,"Printing failed",QString::fromUtf8(e.what()));
        }
    }

    void createMenus()
    {
        auto *fileMenu =
            menuBar()->addMenu("&File");

        auto *openAction =
            fileMenu->addAction("&Open...");

        openAction->setShortcut(
            QKeySequence::Open);

        connect(
            openAction,
            &QAction::triggered,
            this,
            [this]
            {
                const auto path =
                    QFileDialog::getOpenFileName(
                        this,
                        "Open document",
                        QString(),
                        "Print Shop documents (*.sig);;"
                        "All files (*)"
                    );

                if (!path.isEmpty())
                    openDocument(path);
            }
        );

        auto *exportAction = fileMenu->addAction("&Export...");
        connect(exportAction,&QAction::triggered,this,[this]{ exportDocument(); });
        auto *printAction = fileMenu->addAction("&Print...");
        printAction->setShortcut(QKeySequence::Print);
        connect(printAction,&QAction::triggered,this,[this]{ printDocument(); });
        auto *precisionAction = fileMenu->addAction("Precision print (actual size)...");
        connect(precisionAction,&QAction::triggered,this,[this]{ printDocument(true); });
        auto *calibrationAction = fileMenu->addAction("Open &calibration sheet (1 inch)");
        connect(calibrationAction,&QAction::triggered,this,[this]{
            m_preview->setScene(avryj_printshop::Output::calibrationScene());
            setWindowTitle("avryj-printshop - One-inch calibration");
            statusBar()->showMessage("US Letter | Stroke-free 25.4 x 25.4 mm square | Print at actual size");
        });
        auto *compactAction = fileMenu->addAction("Open movable one-inch calibration target");
        connect(compactAction,&QAction::triggered,this,[this]{
            m_preview->setScene(avryj_printshop::Output::compactCalibrationScene());
            setWindowTitle("avryj-printshop - Movable one-inch target");
            statusBar()->showMessage("25.4 mm square | Use File > Precision print and choose actual paper in driver");
        });
        auto *registrationAction = fileMenu->addAction("Open Letter registration sheet (6 x 8 inches)");
        connect(registrationAction,&QAction::triggered,this,[this]{
            m_preview->setScene(avryj_printshop::Output::registrationScene());
            setWindowTitle("avryj-printshop - Letter registration");
            statusBar()->showMessage("Measure crosshair centers: 6 in horizontally, 8 in vertically; center square 1 in");
        });
        fileMenu->addSeparator();

        auto *quitAction =
            fileMenu->addAction("&Quit");

        quitAction->setShortcut(
            QKeySequence::Quit);

        connect(
            quitAction,
            &QAction::triggered,
            this,
            &QWidget::close
        );

        auto *viewMenu =
            menuBar()->addMenu("&View");

        auto *boundsAction =
            viewMenu->addAction(
                "Show object bounds"
            );

        boundsAction->setCheckable(true);
        boundsAction->setChecked(false);

        auto *infoAction = viewMenu->addAction("Document information");
        connect(infoAction,&QAction::triggered,this,[this]{
            const auto *scene = m_preview->scene();
            if (!scene) return;
            auto text = QString("Paper: %1 x %2 mm\nCanvas: %3 x %4 mm\nObjects: %5\n\n")
                .arg(scene->paperSizeMm.width()).arg(scene->paperSizeMm.height())
                .arg(scene->canvasSizeMm().width()).arg(scene->canvasSizeMm().height()).arg(scene->objects.size());
            const auto warnings = avryj_printshop::Output::warnings(*scene);
            text += warnings.isEmpty() ? QString("No known warnings") : warnings.join("\n");
            QMessageBox::information(this,"Document information",text);
        });
        connect(
            boundsAction,
            &QAction::toggled,
            m_preview,
            &PreviewWidget::setShowBounds
        );
        auto *helpMenu = menuBar()->addMenu("&Help");
        auto *diagnosticAction = helpMenu->addAction("Printer diagnostics...");
        connect(diagnosticAction,&QAction::triggered,this,[this]{
            const auto names=QPrinterInfo::availablePrinterNames();
            if (names.isEmpty()) { QMessageBox::information(this,"Printer diagnostics","No printers detected."); return; }
            bool ok=false;
            const auto name=QInputDialog::getItem(this,"Printer diagnostics","Printer (default configuration)",names,0,false,&ok);
            if (!ok) return;
            QPrinter printer(QPrinterInfo::printerInfo(name),QPrinter::HighResolution);
            showPrinterDiagnostics(this,printer);
        });
        auto *updateAction = helpMenu->addAction("Check for &updates...");
        connect(updateAction, &QAction::triggered, this, [this] { m_updates->check(true); });
    }

    UpdateCheck *m_updates = nullptr;
    PreviewWidget *m_preview = nullptr;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setApplicationName(
        "avryj-printshop");

    MainWindow window;

    window.show();

    const auto args = app.arguments();

    if (args.size() > 1)
        window.openDocument(args[1]);

    return app.exec();
}
