#pragma once

#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRegularExpression>
#include <QStatusBar>
#include <QTimer>
#include <QWidget>
#include <functional>
#include <utility>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

// The startup probe is read-only. An accepted offer hands off to the
// separate updater, which waits for this process to exit before deploying.
class UpdateCheck final : public QObject
{
public:
    explicit UpdateCheck(QWidget *window, QStatusBar *status,
                         std::function<bool()> launch = {})
        : QObject(window), m_window(window), m_process(this), m_timeout(this),
          m_offerTimer(this), m_launchOverride(std::move(launch))
    {
        m_notice = new QPushButton(tr("Update available"), status);
        m_notice->setToolTip(tr("A different remote revision was found. Click to update."));
        status->addPermanentWidget(m_notice);
        m_notice->hide();
        connect(m_notice, &QPushButton::clicked, this, [this] { offerUpdate(); });
        m_offerTimer.setSingleShot(true);
        connect(&m_offerTimer, &QTimer::timeout, this, [this] { offerUpdate(); });
        m_timeout.setSingleShot(true);
        m_timeout.setInterval(20000);
        connect(&m_timeout, &QTimer::timeout, this, [this] {
            m_timedOut = true;
            m_process.kill();
        });
        connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            const auto result = m_process.readAllStandardOutput().trimmed();
            finish(!m_timedOut && code == 0 && status == QProcess::NormalExit ? result : QByteArray());
        });
        connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) finish({});
        });
#ifdef Q_OS_WIN
        m_process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
            args->flags |= CREATE_NO_WINDOW;
        });
#endif
    }

    ~UpdateCheck() override
    {
        // Prevent a finished/error callback during member destruction.
        disconnect(&m_process, nullptr, this, nullptr);
        if (m_process.state() != QProcess::NotRunning) {
            m_process.kill();
            m_process.waitForFinished(1000);
        }
    }

    void check(bool interactive = false)
    {
        if (m_promptOpen || m_updaterStarted) return;
        if (m_process.state() != QProcess::NotRunning) {
            // A manual check during startup should report the pending result.
            m_interactive = m_interactive || interactive;
            return;
        }
        m_offerTimer.stop();
        m_interactive = interactive;
        m_timedOut = false;
        m_notice->hide();
#ifdef Q_OS_WIN
        const QDir installed(QCoreApplication::applicationDirPath());
        const auto revision = readStamp(installed.filePath("build-revision.txt"));
        const auto msysRoot = readStamp(installed.filePath("msys-root.txt"));
        const auto bash = QDir(msysRoot).filePath("usr/bin/bash.exe");
        QDir repo(installed);
        bool layout = true;
        for (int i = 0; i < 4; ++i) layout = repo.cdUp() && layout;
        // A standalone CI ZIP is not a managed checkout and should not run
        // commands or probe a network just because it was extracted.
        const auto expected = QDir(repo.filePath("build/windows-release/portable/avryj-printshop"));
        static const QRegularExpression sha("\\A(?:[0-9a-f]{40}|[0-9a-f]{64})\\z");
        if (!layout || expected.absolutePath() != installed.absolutePath() ||
            !sha.match(revision).hasMatch() || msysRoot.isEmpty() ||
            !QFileInfo(bash).isFile() || !QFileInfo::exists(repo.filePath(".git")) ||
            !QFileInfo(repo.filePath("tools/check-windows-updates.sh")).isFile()) {
            unmanaged();
            return;
        }
        m_repoPath = repo.absolutePath();
        m_msysRoot = msysRoot;
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert("MSYSTEM", "UCRT64");
        env.insert("CHERE_INVOKING", "1");
        env.insert("MSYS2_PATH_TYPE", "minimal");
        m_process.setProcessEnvironment(env);
        m_process.setWorkingDirectory(repo.absolutePath());
        m_process.setProgram(bash);
        m_process.setArguments({"--login", "-c", "bash tools/check-windows-updates.sh \"$1\"",
                                "avryj-update-check", revision});
        m_timeout.start();
        m_process.start();
#else
        unmanaged();
#endif
    }

private:
    friend struct UpdateCheckTestAccess;

    bool launchUpdater()
    {
        if (m_launchOverride) return m_launchOverride();
#ifdef Q_OS_WIN
        const auto script = QDir(m_repoPath).filePath("tools/windows-desktop.ps1");
        const auto powershell = QDir(qEnvironmentVariable("SystemRoot", "C:/Windows"))
            .filePath("System32/WindowsPowerShell/v1.0/powershell.exe");
        if (m_repoPath.isEmpty() || m_msysRoot.isEmpty() ||
            !QFileInfo(script).isFile() || !QFileInfo(powershell).isFile()) return false;
        QProcess updater;
        updater.setProgram(powershell);
        updater.setWorkingDirectory(m_repoPath);
        updater.setArguments({"-NoProfile", "-WindowStyle", "Hidden", "-ExecutionPolicy", "Bypass",
                              "-File", QDir::toNativeSeparators(script),
                              "-MsysRoot", QDir::toNativeSeparators(m_msysRoot),
                              "-WaitForProcessId", QString::number(QCoreApplication::applicationPid())});
        updater.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
            args->flags |= CREATE_NO_WINDOW;
        });
        qint64 updaterPid = 0;
        if (!updater.startDetached(&updaterPid)) return false;
        // Transfer foreground permission while the user-initiated offer is
        // still in our process, before closing the main window. Windows can
        // deny or revoke this permission; failure is not a failed launch.
        if (updaterPid > 0)
            AllowSetForegroundWindow(static_cast<DWORD>(updaterPid));
        return true;
#else
        return false;
#endif
    }

    void offerUpdate()
    {
        if (m_promptOpen || m_updaterStarted || !m_window->isVisible() || !m_notice->isVisible()) return;
        // Do not interrupt an already-open print, size-confirmation or other
        // modal dialog (including one opened by a command-line file argument).
        if (QApplication::activeModalWidget()) {
            m_offerTimer.start(250);
            return;
        }
        m_offerTimer.stop();
        m_promptOpen = true;
        QMessageBox offer(QMessageBox::Information, tr("Printshop update available"),
                          tr("A different version of Printshop is available. Update now?\n\n"
                             "Printshop will close while the update installs and reopen when it finishes."),
                          QMessageBox::NoButton, m_window);
        auto *now = offer.addButton(tr("Update now"), QMessageBox::AcceptRole);
        auto *later = offer.addButton(tr("Later"), QMessageBox::RejectRole);
        offer.setDefaultButton(later);
        offer.setEscapeButton(later);
        // A modal dialog is not necessarily the foreground window on Windows.
        // Request activation once, without a persistent always-on-top flag.
        offer.setWindowModality(Qt::WindowModal);
        offer.show();
        offer.raise();
        offer.activateWindow();
        QTimer::singleShot(0, &offer, [&offer] {
            if (offer.isVisible() && !offer.isActiveWindow())
                QApplication::alert(&offer);
        });
        offer.exec();
        if (offer.clickedButton() == now) {
            // Launch first so a failed process start leaves the app usable.
            // The detached updater waits for our exact PID, then also checks
            // that no other Printshop instance is running.
            if (launchUpdater()) {
                m_updaterStarted = true;
                m_notice->hide();
                m_window->close();
            } else {
                QMessageBox::warning(m_window, tr("Couldn't start update"),
                    tr("Printshop is still available. Try again from the update button, "
                       "or close Printshop and use the Update Printshop desktop shortcut."));
            }
        }
        m_promptOpen = false;
    }

    static QString readStamp(const QString &path)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 4096) return {};
        return QString::fromUtf8(file.readAll()).trimmed();
    }

    void unmanaged()
    {
        if (m_interactive)
            QMessageBox::information(m_window, tr("Check for updates"),
                tr("Automatic update checks are available in the managed Windows installation. "
                   "For this build, ask the maintainer for an updated package."));
        m_interactive = false;
    }

    void finish(const QByteArray &result)
    {
        m_timeout.stop();
        // Drain diagnostics, but do not show git or credential-helper output.
        m_process.readAllStandardError();
        const bool interactive = m_interactive;
        handleResult(result, interactive);
    }

    void handleResult(const QByteArray &result, bool interactive)
    {
        m_interactive = false;
        m_notice->setVisible(result == "different");
        if (result == "different") {
            m_offerTimer.start(0); // Both startup and manual checks offer the update.
            return;
        }
        if (!interactive) return; // Offline or startup failure is silent.
        if (result == "current" || result == "ahead") {
            QMessageBox::information(m_window, tr("Check for updates"),
                result == "current" ? tr("Avryj Printshop is up to date.")
                                    : tr("This build is newer than the tracked remote revision."));
        } else {
            QMessageBox::information(m_window, tr("Check for updates"),
                tr("Couldn't check for updates. You can keep using Avryj Printshop normally and try again later."));
        }
    }

    QWidget *m_window;
    QPushButton *m_notice = nullptr;
    QProcess m_process;
    QTimer m_timeout;
    QTimer m_offerTimer;
    QString m_repoPath, m_msysRoot;
    std::function<bool()> m_launchOverride;
    bool m_promptOpen = false;
    bool m_updaterStarted = false;
    bool m_interactive = false;
    bool m_timedOut = false;
};
