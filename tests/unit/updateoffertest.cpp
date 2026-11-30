// Exercise the real Qt offer with synthetic probe results and a fake launcher.
// Never contact the network, run PowerShell, or close the test process.
#include "../../apps/desktop/updatecheck.h"
#include <QApplication>
#include <QMainWindow>
#include <QTest>
#include <QTextStream>
#include <stdexcept>

struct UpdateCheckTestAccess {
    static void result(UpdateCheck &check, const QByteArray &value, bool manual = false)
    { check.handleResult(value, manual); }
    static QPushButton *notice(UpdateCheck &check) { return check.m_notice; }
};

namespace {
void require(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }

void exercise(bool accept, bool launchSucceeds, bool manual = false, bool defer = false)
{
    QMainWindow window;
    int launches = 0, offers = 0, warnings = 0;
    bool offerPresentationOk = false;
    UpdateCheck update(&window, window.statusBar(), [&] { ++launches; return launchSucceeds; });
    window.show();
    QTest::qWait(20);
    QTimer respond;
    respond.setInterval(10);
    QObject::connect(&respond, &QTimer::timeout, &window, [&] {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box) return;
        if (box->windowTitle() == "Printshop update available") {
            ++offers;
            // Offscreen tests cannot measure OS foreground ownership. They
            // can verify that the offer is visible, owned and not sticky.
            offerPresentationOk = box->isVisible() && box->parentWidget() == &window &&
                box->isModal() && !box->windowFlags().testFlag(Qt::WindowStaysOnTopHint);
            for (auto *button : box->buttons()) {
                if (box->buttonRole(button) == (accept ? QMessageBox::AcceptRole : QMessageBox::RejectRole)) {
                    button->click();
                    return;
                }
            }
            box->reject();
        } else if (box->windowTitle() == "Couldn't start update") {
            ++warnings;
            box->accept();
        } else {
            box->reject();
        }
    });
    respond.start();
    // A bounded escape hatch if the offer's controls unexpectedly change.
    QTimer watchdog;
    watchdog.setSingleShot(true);
    QObject::connect(&watchdog, &QTimer::timeout, &window, [] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) dialog->reject();
    });
    watchdog.start(3000);
    for (const QByteArray &quiet : {QByteArray("current"), QByteArray("ahead"), QByteArray()}) {
        UpdateCheckTestAccess::result(update, quiet);
        QTest::qWait(30);
        require(offers == 0 && launches == 0 && !UpdateCheckTestAccess::notice(update)->isVisible(),
                "Current, ahead and offline startup must remain silent");
    }
    if (defer) {
        QDialog other(&window);
        other.setModal(true);
        other.show();
        QTest::qWait(20);
        UpdateCheckTestAccess::result(update, "different", manual);
        QTest::qWait(100);
        require(offers == 0 && launches == 0, "Do not interrupt an existing modal dialog");
        other.close();
        QTest::qWait(400);
    } else {
        UpdateCheckTestAccess::result(update, "different", manual);
        QTest::qWait(100);
    }
    require(offers == 1, "Exactly one actionable offer after a different revision");
    require(offerPresentationOk, "Offer must be visible, owned, modal and not always on top");
    require(launches == (accept ? 1 : 0), "Only explicit acceptance launches the updater");
    require(warnings == (accept && !launchSucceeds ? 1 : 0), "Report launch failure only");
    require(window.isVisible() == !(accept && launchSucceeds), "Close only after successful handoff");
    if (window.isVisible()) {
        require(UpdateCheckTestAccess::notice(update)->isVisible(), "Keep a retry button after Later or failure");
        QTest::qWait(300);
        require(offers == 1, "Do not repeatedly prompt after Later or failure");
    }
}
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    try {
        exercise(false, true);
        exercise(true, true);
        exercise(true, false);
        exercise(false, true, true);
        exercise(false, true, false, true);
        QTextStream(stdout) << "Update offer tests passed.\n";
        return 0;
    } catch (const std::exception &error) {
        QTextStream(stderr) << error.what() << '\n';
        return 1;
    }
}
