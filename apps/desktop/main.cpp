#include "previewwidget.h"
#include "updatecheck.h"
#include "precisionprint.h"
#include "workflowdialogs.h"
#include "sheetdialog.h"
#include "pitchdialog.h"
#include <QDockWidget>
#include <QFileSystemModel>
#include <QTreeView>
#include <QScrollArea>
#include <QToolButton>
#include <QDateTime>
#include <QDir>
#include <QSettings>
#include <QTextBrowser>
#include <QSignalBlocker>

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

        auto *viewer=new QWidget(this); auto *v=new QVBoxLayout(viewer);
        v->setContentsMargins(0,0,0,0);
        auto *toolbar=new QHBoxLayout; auto *minus=new QPushButton("−",viewer); auto *plus=new QPushButton("+",viewer); auto *fit=new QPushButton("Fit",viewer);
        auto *open=new QPushButton("Open…",viewer); auto *exportButton=new QPushButton("Export…",viewer);
        auto *printButton=new QPushButton("Print preview…",viewer); auto *sheetButton=new QPushButton("Sheet layout…",viewer);
        toolbar->addWidget(open);toolbar->addWidget(exportButton);toolbar->addWidget(printButton);toolbar->addWidget(sheetButton);
        connect(open,&QPushButton::clicked,this,[this]{chooseDocument();});
        connect(exportButton,&QPushButton::clicked,this,[this]{exportDocument();});
        connect(printButton,&QPushButton::clicked,this,[this]{printDocument(true);});
        connect(sheetButton,&QPushButton::clicked,this,[this]{openSheet();});
        toolbar->addStretch();v->addLayout(toolbar);
        auto *zoomBar=new QHBoxLayout;zoomBar->addStretch();zoomBar->addWidget(minus);zoomBar->addWidget(plus);zoomBar->addWidget(fit);v->addLayout(zoomBar);
        auto *scroll=new QScrollArea(viewer);scroll->setWidgetResizable(true);scroll->setWidget(m_preview);v->addWidget(scroll,1);
        connect(minus,&QPushButton::clicked,m_preview,[this]{m_preview->zoomBy(1/1.25);});
        connect(plus,&QPushButton::clicked,m_preview,[this]{m_preview->zoomBy(1.25);});
        connect(fit,&QPushButton::clicked,m_preview,[this]{m_preview->resetZoom();});
        setCentralWidget(viewer);
        createPanels();

        setWindowTitle("Avryj Printshop");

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
            auto art=avryj_printshop::Artwork::load(path);
            if (!desktop::confirmSize(art,this)) return;
            m_artwork=std::move(art);
            m_preview->setScene(m_artwork.scene);
            setWindowTitle("Avryj Printshop — "+QFileInfo(path).fileName());
            setDirectory(QFileInfo(path).absolutePath());
            refreshInfo();
            statusBar()->showMessage("Ready — "+QFileInfo(path).fileName());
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
    void createPanels() {
        auto *files=new QDockWidget("Folder",this);files->setObjectName("folderDock");auto *panel=new QWidget(files);auto *l=new QVBoxLayout(panel);
        auto *nav=new QHBoxLayout;auto *up=new QPushButton("Up",panel);auto *browse=new QPushButton("Browse…",panel);nav->addWidget(up);nav->addWidget(browse);l->addLayout(nav);
        m_folderLabel=new QLabel(panel);m_folderLabel->setWordWrap(true);l->addWidget(m_folderLabel);
        m_model=new QFileSystemModel(this);m_model->setFilter(QDir::AllDirs|QDir::Files|QDir::NoDotAndDotDot);m_model->setNameFilters({"*.sig","*.png","*.jpg","*.jpeg","*.tif","*.tiff"});m_model->setNameFilterDisables(false);
        m_tree=new QTreeView(panel);m_tree->setModel(m_model);m_tree->setRootIsDecorated(false);m_tree->setItemsExpandable(false);for(int i=1;i<4;++i)m_tree->hideColumn(i);m_tree->setHeaderHidden(true);l->addWidget(m_tree);
        connect(up,&QPushButton::clicked,this,[this]{QDir dir(m_directory);if(dir.cdUp())setDirectory(dir.absolutePath());});
        connect(browse,&QPushButton::clicked,this,[this]{auto dir=QFileDialog::getExistingDirectory(this,"Choose artwork directory",m_directory);if(!dir.isEmpty())setDirectory(dir);});
        connect(m_tree,&QTreeView::doubleClicked,this,[this](const QModelIndex &i){auto p=m_model->fileInfo(i);if(p.isDir())setDirectory(p.absoluteFilePath());else openDocument(p.absoluteFilePath());});
        files->setWidget(panel);addDockWidget(Qt::LeftDockWidgetArea,files);m_folderAction=files->toggleViewAction();setDirectory(QSettings().value("workspace/lastDirectory",QDir::homePath()).toString());
        auto *info=new QDockWidget("Document information",this);info->setObjectName("documentDock");auto *right=new QWidget(info);auto *r=new QVBoxLayout(right);m_units=new QComboBox(right);m_units->addItems(desktop::availableUnits());m_units->setCurrentText(desktop::unitPreference());r->addWidget(new QLabel("Physical units",right));r->addWidget(m_units);
        m_info=new QPlainTextEdit(right);m_info->setReadOnly(true);m_info->setMinimumWidth(240);r->addWidget(m_info);info->setWidget(right);addDockWidget(Qt::RightDockWidgetArea,info);m_infoAction=info->toggleViewAction();
        connect(m_units,&QComboBox::currentTextChanged,this,[this](const QString &unit){QSettings().setValue("display/unit",unit);refreshInfo();});refreshInfo();
    }
    void setDirectory(const QString &path) {m_directory=QDir(path).exists()?QDir(path).absolutePath():QDir::homePath();QSettings().setValue("workspace/lastDirectory",m_directory);m_folderLabel->setText(m_directory);m_tree->setRootIndex(m_model->setRootPath(m_directory));}
    void refreshInfo() {
        const auto *scene=m_preview->scene();if(!scene){m_info->setPlainText("Open an artwork to inspect its format and properties.");return;}
        const auto unit=m_units->currentText();QStringList lines;
        lines<< (m_artwork.path.isEmpty()?QString("Generated calibration document"):QFileInfo(m_artwork.path).fileName()) <<m_artwork.explanation
             <<"Paper: "+desktop::sizeText(scene->paperSizeMm,unit)<<"Canvas: "+desktop::sizeText(scene->canvasSizeMm(),unit);
        if(m_artwork.isRaster()) {const auto &p=m_artwork.pixels;lines<<QString("Pixels: %1 × %2\nEffective DPI: %3 × %4\nDecoded depth: %5 bits/pixel\nAlpha: %6\nProfile: %7")
            .arg(p.width()).arg(p.height()).arg(p.width()*25.4/scene->paperSizeMm.width(),0,'f',2).arg(p.height()*25.4/scene->paperSizeMm.height(),0,'f',2).arg(p.depth()).arg(p.hasAlphaChannel()?"present":"none").arg(p.colorSpace().isValid()?QString("valid decoded profile (no conversion applied)"):QString("not available"));
            lines<<(m_artwork.sizeFromMetadata?"Physical size: explicit file density":"Physical size: manually confirmed");}
        const auto warnings=avryj_printshop::Output::warnings(*scene);lines<< (warnings.isEmpty()?QString("No known rendering warnings"):QString("Rendering warnings:\n")+warnings.join("\n"));m_info->setPlainText(lines.join("\n\n"));
    }
    void generated(avryj_printshop::PmwScene scene, const QString &description) {m_artwork={};m_artwork.scene=std::move(scene);m_artwork.explanation=description;m_preview->setScene(m_artwork.scene);refreshInfo();}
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
        desktop::ExportDialog dialog(m_artwork,this);
        if(dialog.exec()==QDialog::Accepted)statusBar()->showMessage("Exported: "+dialog.exportedPath());
    }

    void chooseDocument() {
        const auto path=QFileDialog::getOpenFileName(this,"Open document",m_directory,avryj_printshop::Artwork::openFilter());
        if(!path.isEmpty())openDocument(path);
    }
    void openSheet() {
        QPrinter printer(QPrinter::HighResolution);desktop::ensurePreviewPage(printer);
        desktop::SheetDialog d(m_artwork,printer,m_directory,this);
        if(d.exec()==QDialog::Accepted)statusBar()->showMessage(desktop::submissionText(printer));
    }
    void printDocument(bool precision = false)
    {
        using namespace avryj_printshop;
        const auto *scene = m_preview->scene();
        if (!scene) return;
        OutputOptions options;
        tracePrintStep(precision?"Precision print: constructing printer":"Original print: constructing printer");
        QPrinter printer(QPrinter::HighResolution);
        auto paper = scene->paperSizeMm;
        const auto orientation = paper.width() > paper.height() ? QPageLayout::Landscape : QPageLayout::Portrait;
        if (orientation == QPageLayout::Landscape) paper.transpose();
        if (!precision) {
            printer.setPageSize(QPageSize(paper,QPageSize::Millimeter,QString(),QPageSize::ExactMatch));
            printer.setPageOrientation(orientation);
        }
        desktop::ensurePreviewPage(printer);
        try {
            if (precision) {
                tracePrintStep("Precision print: constructing placement dialog");
                PrecisionPrintDialog placement(*scene,printer,this);
                if (placement.exec() != QDialog::Accepted) return;
                if (!approveOutput(*scene,options)) return;
                if (!desktop::printerReady(printer)) return;
                options.area = placement.area();
                printer.setDocName("Avryj Printshop - precision artwork");
                tracePrintStep("Precision print: submitting artwork");
                printPlaced(printer,*scene,options,placement.placement());
                tracePrintStep("Precision print: submission returned");
            } else {
                if (!desktop::choosePrintDestination(printer,this) || !approveOutput(*scene,options)) return;
                printer.setDocName("Avryj Printshop - original document");
                Output::print(printer,*scene,options);
            }
            logPrintEvent(desktop::submissionText(printer)+" | "+desktop::destinationText(printer)+" | Qt state: "+desktop::printerStateText(printer));
            statusBar()->showMessage(desktop::submissionText(printer));
        } catch (const std::exception &e) {
            tracePrintStep("Print: caught standard exception");
            logPrintEvent("Print failed: "+QString::fromUtf8(e.what()));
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
                        m_directory,
                        avryj_printshop::Artwork::openFilter()
                    );

                if (!path.isEmpty())
                    openDocument(path);
            }
        );

        auto *exportAction = fileMenu->addAction("&Export...");
        connect(exportAction,&QAction::triggered,this,[this]{ exportDocument(); });
        auto *batchAction=fileMenu->addAction("Batch conversion…");
        connect(batchAction,&QAction::triggered,this,[this]{desktop::BatchDialog d(m_directory,this);d.exec();});
        auto *printAction = fileMenu->addAction("&Print preview…");
        printAction->setShortcut(QKeySequence::Print);
        connect(printAction,&QAction::triggered,this,[this]{ printDocument(true); });
        auto *sheetAction=fileMenu->addAction("Multi-item precision sheet…");
        connect(sheetAction,&QAction::triggered,this,[this]{openSheet();});
        auto *precisionAction = fileMenu->addAction("Original document print (native dialog)…");
        connect(precisionAction,&QAction::triggered,this,[this]{ printDocument(false); });
        auto *calibrationAction = fileMenu->addAction("Open Letter calibration sheet (centered 1-inch square)");
        connect(calibrationAction,&QAction::triggered,this,[this]{
            generated(avryj_printshop::Output::calibrationScene(),"Letter calibration sheet: one-inch black square centered in a 6.5 × 9-inch canvas. For a square with no surrounding whitespace, open the movable target instead.");
            setWindowTitle("avryj-printshop - One-inch calibration");
            statusBar()->showMessage("US Letter | Stroke-free 25.4 x 25.4 mm square | Print at actual size");
        });
        auto *compactAction = fileMenu->addAction("Open movable calibration square (1 × 1 inch)");
        connect(compactAction,&QAction::triggered,this,[this]{
            generated(avryj_printshop::Output::compactCalibrationScene(),"Movable one-inch square: the entire canvas measures 25.4 × 25.4 mm, with no surrounding whitespace. Use precision print or sheet layout to position it.");
            setWindowTitle("avryj-printshop - Movable one-inch target");
            statusBar()->showMessage("25.4 mm square | Use Print preview and choose actual paper in Printer settings");
        });
        auto *registrationAction = fileMenu->addAction("Open Letter registration sheet (6 x 8 inches)");
        connect(registrationAction,&QAction::triggered,this,[this]{
            generated(avryj_printshop::Output::registrationScene(),"Letter registration sheet: measure the 6 × 8-inch crosshair spans and the center one-inch square.");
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

        viewMenu->addAction(m_folderAction);viewMenu->addAction(m_infoAction);
        auto *preferences=viewMenu->addAction("Preferences…");
        connect(preferences,&QAction::triggered,this,[this]{desktop::showPreferences(this);{QSignalBlocker b(m_units);m_units->clear();m_units->addItems(desktop::availableUnits());m_units->setCurrentText(desktop::unitPreference());}refreshInfo();});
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
        auto *toolsMenu=menuBar()->addMenu("&Tools");
        auto *pitchAction=toolsMenu->addAction("Lenticular pitch testing / Lentigram inspector…");
        connect(pitchAction,&QAction::triggered,this,[this]{desktop::PitchDialog dialog(m_directory,this);dialog.exec();});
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
        auto *traceAction=helpMenu->addAction("Print troubleshooting log…");
        connect(traceAction,&QAction::triggered,this,[this]{
            QDialog dialog(this);dialog.setWindowTitle("Print troubleshooting log");
            auto *layout=new QVBoxLayout(&dialog);
            auto *text=new QPlainTextEdit(printTraceReport(),&dialog);text->setReadOnly(true);layout->addWidget(text);
            auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close,&dialog);
            auto *copy=buttons->addButton("Copy log",QDialogButtonBox::ActionRole);
            connect(copy,&QPushButton::clicked,&dialog,[text]{QApplication::clipboard()->setText(text->toPlainText());});
            connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);layout->addWidget(buttons);
            dialog.resize(680,420);dialog.exec();
        });
        auto *updateAction = helpMenu->addAction("Check for &updates...");
        connect(updateAction, &QAction::triggered, this, [this] { m_updates->check(true); });
    }

    avryj_printshop::Artwork m_artwork;
    QString m_directory; QLabel *m_folderLabel=nullptr; QFileSystemModel *m_model=nullptr; QTreeView *m_tree=nullptr;
    QComboBox *m_units=nullptr;QPlainTextEdit *m_info=nullptr;QAction *m_folderAction=nullptr,*m_infoAction=nullptr;
    UpdateCheck *m_updates = nullptr;
    PreviewWidget *m_preview = nullptr;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setApplicationName(
        "avryj-printshop");

    QApplication::setOrganizationName("avryj");
    initializePrintTrace();
    tracePrintStep("Application started");
    MainWindow window;

    window.show();

    const auto args = app.arguments();

    if (args.size() > 1)
        window.openDocument(args[1]);

    return app.exec();
}
