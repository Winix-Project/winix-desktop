// SPDX-License-Identifier: GPL-2.0-or-later
#include "settingsdialog.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("winix-desktop-settings"));
    app.setDesktopFileName(QStringLiteral("org.winix.Desktop"));
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Winix Desktop settings"));
    parser.addHelpOption();
    parser.addOption({QStringLiteral("command"), QStringLiteral("Installed activation command"), QStringLiteral("path"),
                      QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("winix-desktop"))});
    parser.addOption({QStringLiteral("no-restart"), QStringLiteral("Apply on next Plasma start")});
    parser.process(app);
    WinixDesktop::SettingsDialog dialog(parser.value(QStringLiteral("command")), !parser.isSet(QStringLiteral("no-restart")));
    dialog.show();
    return app.exec();
}
