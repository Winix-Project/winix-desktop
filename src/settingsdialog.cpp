// SPDX-License-Identifier: GPL-2.0-or-later
#include "settingsdialog.h"
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QVBoxLayout>

namespace WinixDesktop {
SettingsDialog::SettingsDialog(const QString &command, bool restart, QWidget *parent)
    : QDialog(parent), m_command(command), m_restart(restart)
{
    setWindowTitle(tr("Winix Desktop"));
    setWindowIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop")));
    setMinimumWidth(360);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 16);
    layout->setSpacing(16);
    layout->setSizeConstraint(QLayout::SetFixedSize);
    m_enabled = new QCheckBox(tr("Enable Winix Desktop"), this);
    m_enabled->setObjectName(QStringLiteral("enableWinixDesktop"));
    m_enabled->setToolTip(tr("Use the Winix desktop menu. Disabling restores your previous desktop menu."));
    layout->addWidget(m_enabled);
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("settingsStatus"));
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_status->setFixedWidth(320);
    layout->addWidget(m_status);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
    layout->addWidget(buttons);
    connect(m_enabled, &QCheckBox::clicked, this, [this](bool enabled) {
        m_error.clear();
        run(enabled ? QStringLiteral("--enable") : QStringLiteral("--disable"));
    });
    connect(&m_process, &QProcess::finished, this, &SettingsDialog::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            failed(tr("Could not open Winix Desktop settings: %1").arg(m_process.errorString()));
    });
    run(QStringLiteral("--status"));
}

void SettingsDialog::reject()
{
    if (!m_busy)
        QDialog::reject();
}

void SettingsDialog::run(const QString &operation)
{
    m_reading = operation == QStringLiteral("--status");
    m_busy = true;
    m_enabled->setEnabled(false);
    m_status->setText(m_reading ? tr("Loading…") : tr("Applying…"));
    m_status->show();
    QStringList arguments{operation};
    if (!m_restart && !m_reading)
        arguments << QStringLiteral("--no-restart");
    m_process.start(m_command, arguments);
}

void SettingsDialog::failed(const QString &message)
{
    m_busy = false;
    m_enabled->setEnabled(false);
    m_status->setText(message);
    m_status->show();
}

void SettingsDialog::finished(int exitCode, QProcess::ExitStatus exitStatus)
{
    const QByteArray output = m_process.readAllStandardOutput();
    const QString detail = QString::fromUtf8(m_process.readAllStandardError()).trimmed();
    const bool success = exitStatus == QProcess::NormalExit && exitCode == 0;
    if (!m_reading) {
        if (!success)
            m_error = tr("Could not finish applying the change. %1").arg(detail);
        run(QStringLiteral("--status"));
        return;
    }
    const QJsonObject state = QJsonDocument::fromJson(output).object();
    if (!success || !state.value(QStringLiteral("enabled")).isBool()) {
        failed(tr("Could not read the desktop setting. %1").arg(detail));
        return;
    }
    m_enabled->setChecked(state.value(QStringLiteral("enabled")).toBool());
    m_enabled->setEnabled(true);
    m_busy = false;
    m_status->setText(m_error);
    m_status->setVisible(!m_error.isEmpty());
}
}
