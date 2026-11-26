#include "previewwidget.h"

#include <printworks/pmwreader.h>
#include <printworks/pmwscenereader.h>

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

#include <exception>
#include <utility>

class MainWindow : public QMainWindow
{
public:
    MainWindow()
    {
        m_preview = new PreviewWidget(this);

        setCentralWidget(m_preview);

        setWindowTitle("Printworks");

        setAcceptDrops(true);

        resize(1000, 800);

        createMenus();

        statusBar()->showMessage("Ready");
    }

    void openDocument(const QString &path)
    {
        try
        {
            const auto document =
                printworks::PmwReader::read(path);

            auto scene =
                printworks::PmwSceneReader::read(
                    document
                );

            const auto status = QString(
                "%1 x %2 native units | %3 objects"
            )
                .arg(scene.pageSize.width())
                .arg(scene.pageSize.height())
                .arg(scene.objects.size());

            m_preview->setScene(
                std::move(scene));

            setWindowTitle(
                QString("Printworks - %1")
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
        boundsAction->setChecked(true);

        connect(
            boundsAction,
            &QAction::toggled,
            m_preview,
            &PreviewWidget::setShowBounds
        );
    }

    PreviewWidget *m_preview = nullptr;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setApplicationName(
        "Printworks");

    MainWindow window;

    window.show();

    const auto args = app.arguments();

    if (args.size() > 1)
        window.openDocument(args[1]);

    return app.exec();
}
