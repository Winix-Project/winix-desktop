// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QDialog>
#include <QProcess>

class QCheckBox;
class QLabel;

namespace WinixDesktop {
class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(const QString &command, bool restart = true, QWidget *parent = nullptr);
    void reject() override;

private:
    void run(const QString &operation);
    void finished(int exitCode, QProcess::ExitStatus exitStatus);
    void failed(const QString &message);
    QString m_command;
    bool m_restart;
    bool m_reading = false;
    bool m_busy = false;
    QString m_error;
    QProcess m_process;
    QCheckBox *m_enabled;
    QLabel *m_status;
};
}
