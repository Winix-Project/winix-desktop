// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from the Winix Explorer template implementation; all resources are local.
#include "officetemplates.h"
#include "menuicons.h"
#include <KDirNotify>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegateFactory>
#include <KIO/StoredTransferJob>
#include <KLocalizedString>
#include <QFile>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>

namespace WinixDesktop {
void addOfficeTemplates(QMenu &menu, const QUrl &directory,std::function<void(const QString &,const QString &)> create) {
    const QList<QPair<QString,QString>> formats{
        {QStringLiteral(".docx"),i18nd("winixdesktop","Word Document (.docx)")},
        {QStringLiteral(".pptx"),i18nd("winixdesktop","PowerPoint Presentation (.pptx)")},
        {QStringLiteral(".xlsx"),i18nd("winixdesktop","Excel Worksheet (.xlsx)")}};
    for(const auto &[extension,label]:formats) {
        auto *action=menu.addAction(label);
        const auto icon=extension==QLatin1String(".docx")?QStringLiteral("application-vnd.ms-word")
            :extension==QLatin1String(".pptx")?QStringLiteral("application-vnd.ms-powerpoint"):QStringLiteral("application-vnd.ms-excel");
        action->setIcon(newItemIcon(icon));
        action->setProperty("winixdesktop.showIcon",true);
        action->setProperty("winixdesktop.template",extension);
        QObject::connect(action,&QAction::triggered,&menu,[directory,extension,label,create] {
            if(create) {create(extension,i18nd("winixdesktop","New %1",label.section(QStringLiteral(" (."),0,0))+extension);return;}
            auto *dialog=new QInputDialog;
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->setWindowTitle(label);
            dialog->setLabelText(i18nd("winixdesktop","File name:"));
            dialog->setTextValue(i18nd("winixdesktop","New %1",label.section(QStringLiteral(" (."),0,0))+extension);
            QObject::connect(dialog,&QInputDialog::textValueSelected,dialog,[dialog,directory,extension,label](QString name) {
                name=name.trimmed();
                if(name.isEmpty() || name==QLatin1String(".") || name==QLatin1String("..") || name.contains(u'/') || name.contains(QChar::Null)) {
                    QMessageBox::warning(nullptr,label,i18nd("winixdesktop","Enter a file name without a folder path.")); return;
                }
                if(!name.endsWith(extension,Qt::CaseInsensitive)) name+=extension;
                QFile source(QStringLiteral(":/winixdesktop/templates/blank")+extension);
                if(!source.open(QIODevice::ReadOnly)) {
                    QMessageBox::warning(nullptr,label,i18nd("winixdesktop","The bundled template could not be read.")); return;
                }
                QUrl destination=directory;
                destination.setPath(directory.path().endsWith(u'/')?directory.path()+name:directory.path()+u'/'+name);
                auto *job=KIO::storedPut(source.readAll(),destination,-1);
                job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled,nullptr));
                KIO::FileUndoManager::self()->recordJob(KIO::FileUndoManager::Put,{},destination,job);
                QObject::connect(job,&KJob::result,job,[directory](KJob *result) {
                    if(!result->error()) org::kde::KDirNotify::emitFilesAdded(directory.adjusted(QUrl::StripTrailingSlash));
                });
            });
            dialog->open();
        });
    }
}
}
