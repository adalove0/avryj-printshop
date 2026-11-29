#pragma once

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

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

// A read-only notification. Installing an update remains the job of the
// separate desktop updater, after the application has been closed.
class UpdateCheck final : public QObject
{
public:
    explicit UpdateCheck(QWidget *window, QStatusBar *status)
        : QObject(window), m_window(window), m_process(this), m_timeout(this)
    {
        m_notice = new QPushButton(tr("Update available"), status);
        m_notice->setToolTip(tr("A new remote revision was found. Click for update instructions."));
        status->addPermanentWidget(m_notice);
        m_notice->hide();
        connect(m_notice, &QPushButton::clicked, this, [this] {
            QMessageBox::information(m_window, tr("Avryj Printshop update available"),
                tr("A different revision of Avryj Printshop is available on the remote branch.\n\n"
                   "When you're ready, close Avryj Printshop and double-click Update Printshop on your desktop.\n\n"
                   "You can keep using this version until then."));
        });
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
        if (m_process.state() != QProcess::NotRunning) {
            // A manual check during startup should report the pending result.
            m_interactive = m_interactive || interactive;
            return;
        }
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
        m_interactive = false;
        m_notice->setVisible(result == "different");
        if (!interactive) return; // Offline or startup failure is silent.
        if (result == "different") {
            m_notice->click();
        } else if (result == "current" || result == "ahead") {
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
    bool m_interactive = false;
    bool m_timedOut = false;
};
