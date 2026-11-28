// SPDX-License-Identifier: GPL-2.0-or-later
#include "settingsdialog.h"
#include <QCheckBox>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

class SettingsTest : public QObject {
    Q_OBJECT
    QTemporaryDir profile;
    QString command;
    QString failRestart;

    void write(const QString &path, const QByteArray &content) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(content), content.size());
    }
    QByteArray run(const QString &program, const QStringList &arguments) {
        QProcess process;
        process.start(program, arguments);
        if (!process.waitForFinished(30000) || process.exitCode() != 0)
            qFatal("Command failed [%s %s]: %s; %s", qPrintable(program), qPrintable(arguments.join(QLatin1Char(' '))),
                   qPrintable(process.errorString()), process.readAllStandardError().constData());
        return process.readAllStandardOutput();
    }
    bool enabled() {
        return QJsonDocument::fromJson(run(command, {QStringLiteral("--status")})).object().value(QStringLiteral("enabled")).toBool();
    }
    void capture(WinixDesktop::SettingsDialog &dialog, const QString &name) {
        // Allow the native layout request after a dynamic error/visibility change.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        const QString directory = qEnvironmentVariable("WINIX_DESKTOP_SETTINGS_QA_DIR");
        if (!directory.isEmpty()) {
            QDir().mkpath(directory);
            QVERIFY(dialog.grab().save(directory + QLatin1Char('/') + name + QStringLiteral(".png")));
        }
    }

private Q_SLOTS:
    void initTestCase() {
        QVERIFY(profile.isValid());
        const QString base = profile.path();
        const QString root = QString::fromUtf8(WINIX_DESKTOP_SOURCE_DIR);
        command = root + QStringLiteral("/tools/winix-desktop");
        failRestart = base + QStringLiteral("/restart-fails");
        qputenv("HOME", base.toUtf8());
        qputenv("XDG_CONFIG_HOME", (base + QStringLiteral("/config")).toUtf8());
        qputenv("XDG_STATE_HOME", (base + QStringLiteral("/state")).toUtf8());
        qputenv("XDG_DATA_HOME", (base + QStringLiteral("/data")).toUtf8());
        qputenv("WINIX_DESKTOP_TEST_RESTART_FAILURE", failRestart.toUtf8());
        for (const QString &directory : {QStringLiteral("/config"), QStringLiteral("/bin"),
             QStringLiteral("/data/winixdesktop/plugins/plasma/containmentactions"),
             QStringLiteral("/data/winixdesktop/desktop-icons")})
            QVERIFY(QDir().mkpath(base + directory));
        write(base + QStringLiteral("/config/user-dirs.dirs"), ("XDG_DESKTOP_DIR=\"" + base + "/Desktop\"\n").toUtf8());
        QVERIFY(QFile::copy(QString::fromUtf8(WINIX_DESKTOP_TEST_PLUGIN),
            base + QStringLiteral("/data/winixdesktop/plugins/plasma/containmentactions/org.winix.desktop.contextmenu.so")));
        const QString bundle = QFileInfo(QString::fromUtf8(WINIX_DESKTOP_TEST_PLUGIN)).absolutePath() + QStringLiteral("/winixdesktop");
        const QString target = base + QStringLiteral("/data/winixdesktop/plugins/plasma/containmentactions/winixdesktop");
        QDirIterator files(bundle, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const auto source = files.next();
            const auto destination = target + QLatin1Char('/') + QDir(bundle).relativeFilePath(source);
            if (files.fileInfo().isDir()) QVERIFY(QDir().mkpath(destination));
            else {QVERIFY(QDir().mkpath(QFileInfo(destination).absolutePath())); QVERIFY(QFile::copy(source, destination));}
        }
        const QDir artwork(root + QStringLiteral("/resources/desktop-icons"));
        for (const QString &name : artwork.entryList({QStringLiteral("*.svg")}, QDir::Files))
            QVERIFY(QFile::copy(artwork.filePath(name), base + QStringLiteral("/data/winixdesktop/desktop-icons/") + name));
        const QString systemctl = base + QStringLiteral("/bin/systemctl");
        write(systemctl, "#!/bin/sh\ncase \"$*\" in *show*) echo loaded; exit 0;; *is-active*) exit 0;; esac\nif [ -f \"$WINIX_DESKTOP_TEST_RESTART_FAILURE\" ]; then\n echo 'Test: Plasma restart failed' >&2\n exit 1\nfi\nexit 0\n");
        QVERIFY(QFile::setPermissions(systemctl, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("PATH", (base + QStringLiteral("/bin:") + qEnvironmentVariable("PATH")).toUtf8());
        run(QStringLiteral("kwriteconfig6"), {QStringLiteral("--file"), QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"),
            QStringLiteral("--group"), QStringLiteral("ActionPlugins"), QStringLiteral("--group"), QStringLiteral("0"),
            QStringLiteral("--key"), QStringLiteral("RightButton;NoModifier"), QStringLiteral("org.kde.switchdesktop")});
    }
    void defaultAndPersistentToggle() {
        run(command, {QStringLiteral("--initialize")});
        QVERIFY(enabled());
        {
            WinixDesktop::SettingsDialog dialog(command);
            dialog.show();
            auto *option = dialog.findChild<QCheckBox *>();
            QCOMPARE(dialog.findChildren<QCheckBox *>().size(), 1);
            QCOMPARE(option->text(), QStringLiteral("Enable Winix Desktop"));
            QTRY_VERIFY(option->isEnabled());
            QVERIFY(option->isChecked());
            capture(dialog, QStringLiteral("enabled"));
            option->click();
            QVERIFY(!option->isEnabled());
            QTRY_VERIFY(option->isEnabled());
            QVERIFY(!option->isChecked());
            QVERIFY(!enabled());
        }
        run(command, {QStringLiteral("--initialize")});
        QVERIFY(!enabled());
        const auto state = QJsonDocument::fromJson(run(command, {QStringLiteral("--status")})).object();
        QCOMPARE(state.value(QStringLiteral("plugin")).toString(), QStringLiteral("org.kde.switchdesktop"));
        WinixDesktop::SettingsDialog reopened(command);
        reopened.show();
        auto *option = reopened.findChild<QCheckBox *>();
        QTRY_VERIFY(option->isEnabled());
        QVERIFY(!option->isChecked());
        capture(reopened, QStringLiteral("disabled"));
    }
    void restartFailureAndRecovery() {
        write(failRestart, "fail\n");
        WinixDesktop::SettingsDialog dialog(command);
        dialog.show();
        auto *option = dialog.findChild<QCheckBox *>();
        auto *status = dialog.findChild<QLabel *>();
        QTRY_VERIFY(option->isEnabled());
        option->click();
        QTRY_VERIFY(option->isEnabled());
        QVERIFY(status->isVisible());
        QVERIFY(status->text().contains(QStringLiteral("Could not finish applying")));
        // A failed reload restores the original configured choice.
        QVERIFY(!option->isChecked());
        QVERIFY(!enabled());
        capture(dialog, QStringLiteral("restart-error"));
        QVERIFY(QFile::remove(failRestart));
        option->click();
        QTRY_VERIFY(option->isEnabled());
        QVERIFY(option->isChecked());
        QVERIFY(enabled());
        option->click();
        QTRY_VERIFY(option->isEnabled());
        QVERIFY(!option->isChecked());
        QVERIFY(!status->isVisible());
    }
    void unavailableCommand() {
        WinixDesktop::SettingsDialog dialog(profile.path() + QStringLiteral("/missing"));
        dialog.show();
        auto *option = dialog.findChild<QCheckBox *>();
        auto *status = dialog.findChild<QLabel *>();
        QTRY_VERIFY(status->text().contains(QStringLiteral("Could not open")));
        QVERIFY(!option->isEnabled());
        dialog.reject();
        QVERIFY(!dialog.isVisible());
    }
};
QTEST_MAIN(SettingsTest)
#include "settings-test.moc"
