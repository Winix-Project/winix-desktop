// SPDX-License-Identifier: GPL-2.0-or-later
#include "itemmenus.h"
#include "menubuilder.h"
#include "defaultitemcreation_p.h"
#include "samefolderpaste.h"
#include <KIO/CopyJob>
#include <KIO/JobUiDelegate>
#include <KIO/JobUiDelegateFactory>
#include <KLocalizedString>
#include <QFile>
#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWidgetAction>
#include <QPushButton>
using namespace WinixDesktop;
class NativeWidgetAction:public QWidgetAction {
public:
    using QWidgetAction::QWidgetAction;
    int created=0,released=0;
    QPointer<QPushButton> button;
protected:
    QWidget *createWidget(QWidget *parent) override {
        ++created;button=new QPushButton("Native provider",parent);
        connect(button,&QPushButton::clicked,this,&QAction::trigger);
        return button;
    }
    void deleteWidget(QWidget *widget) override {++released;QWidgetAction::deleteWidget(widget);}
};
class ExperienceTest:public QObject {
    Q_OBJECT
private Q_SLOTS:
    void recycleBinLabelsAreLocal() {
        const auto before=i18ndc("kio6","@action:inmenu","Empty Trash");
        QAction empty(before,this);empty.setObjectName("emptyTrash");
        QAction configure("Configure",this);configure.setProperty("winixdesktop.command","configure trash");
        QSignalSpy triggered(&empty,&QAction::triggered);
        {
            QMenu menu;menu.addAction(&empty);menu.addAction(&configure);
            arrangeItemMenu(menu,"C4");
            QCOMPARE(empty.text(),QString("Empty Recycle Bin"));
            QCOMPARE(configure.text(),QString("Configure Recycle Bin…"));
            QCOMPARE(i18ndc("kio6","@action:inmenu","Empty Trash"),before);
            empty.trigger();QCOMPARE(triggered.size(),1);
        }
        QCOMPARE(empty.text(),before);
        QAction proxy;
        MenuBuilder::bind(proxy,&empty,QStringLiteral("Empty Recycle Bin"));
        QCOMPARE(proxy.text(),QString("Empty Recycle Bin"));QCOMPARE(empty.text(),before);
        empty.setEnabled(false);QVERIFY(!proxy.isEnabled());
        empty.setEnabled(true);QVERIFY(proxy.isEnabled());
        proxy.trigger();QCOMPARE(triggered.size(),2);QCOMPARE(empty.text(),before);
    }
    void itemExclusions_data() {
        QTest::addColumn<QString>("surface");
        QTest::addColumn<bool>("clipboard");
        QTest::addColumn<bool>("managed");
        QTest::addColumn<QStringList>("excluded");
        const QStringList common{"activities","move to new folder","slideshow","new","copy to","move to"};
        for(const auto &id:QStringList{"A2","A3","A4","A5","A6","A7","A12","B12","C4"})for(bool clipboard:{false,true})for(bool managed:{false,true}) {
            if(managed && !QStringList{"A2","A4","A5","B12","C4"}.contains(id))continue;
            auto excluded=common;
            if(!managed && id=="A2")excluded<<"start"<<"empty trash"<<"configure trash";
            if(!managed && id=="A6")excluded<<"pin";
            if(!managed && id=="A4")excluded<<"give access to"<<"start";
            if((id!="A3" && id!="A4") || !clipboard)excluded<<"paste";
            if(QStringList{"A2","A5","A7","A12"}.contains(id))excluded<<"open terminal";
            if(id=="A4" || id=="A12")excluded<<"shortcut";
            if(id=="A12")excluded<<"open"<<"open with"<<"open as administrator"<<"show target"<<"rename"<<"duplicate"<<"movetotrash"
                <<"empty trash"<<"configure trash"<<"compress"<<"share"<<"give access to"<<"assign tags"<<"pin"<<"start"<<"copy to"<<"move to"
                <<"open window"<<"open kde partition manager"<<"shortcut properties"<<"third party";
            if(id=="B12" || id=="C4") {
                excluded<<"open with"<<"open as administrator"<<"show target"<<"open terminal"<<"duplicate"<<"shortcut"<<"compress"
                    <<"share"<<"give access to"<<"assign tags"<<"pin"<<"copy to"<<"move to"<<"restore"<<"third party";
                if(id=="B12")excluded<<"empty trash"<<"configure trash";
                else excluded<<"start"<<"open kde partition manager";
            }
            if(managed)excluded<<"open with"<<"copy"<<"cut"<<"duplicate"<<"compress"<<"movetotrash"<<"deletefile"
                <<"copy path"<<"share"<<"assign tags"<<"shortcut properties";
            QTest::newRow(qPrintable(id+(clipboard?"-clipboard":"-empty")+(managed?"-managed":"")))<<id<<clipboard<<managed<<excluded;
        }
    }
    void itemExclusions() {
        QFETCH(QString,surface);QFETCH(bool,clipboard);QFETCH(bool,managed);QFETCH(QStringList,excluded);
        QMenu menu;
        const QStringList keys{"properties","open","open window","open with","open as administrator","show target","open terminal","copy","cut","paste","duplicate","shortcut","rename",
            "compress","movetotrash","deletefile","copy path","share","assign tags","pin","start","copy to","move to","restore",
            "empty trash","configure trash","give access to","open kde partition manager","shortcut properties","activities","move to new folder","slideshow","new","third party"};
        QHash<QString,QAction *> native;
        for(const auto &key:keys) {
            auto *action=menu.addAction(key);action->setProperty("winixdesktop.command",key);native.insert(key,action);
        }
        native["paste"]->setEnabled(clipboard);
        QAction *hide=nullptr;
        if(managed){hide=menu.addAction("Hide");hide->setProperty("winixdesktop.command","hide");hide->setEnabled(false);}
        native["third party"]->setCheckable(true);native["third party"]->setChecked(true);
        QSignalSpy copy(native["copy"],&QAction::triggered),removed(native["move to new folder"],&QAction::triggered);
        arrangeItemMenu(menu,surface,managed);
        for(const auto &key:keys)QCOMPARE(menu.actions().contains(native[key]),!excluded.contains(key));
        QCOMPARE(removed.size(),0); // Removing an action must never invoke it.
        QCOMPARE(menu.actions().last(),native["properties"]);
        QVERIFY(native["third party"]->isChecked());
        native["copy"]->trigger();QCOMPARE(copy.size(),1);
        // Exclusions are local to this menu: native actions remain usable elsewhere.
        native["move to new folder"]->trigger();QCOMPARE(removed.size(),1);
        if(hide){QVERIFY(menu.actions().contains(hide));QVERIFY(!hide->isEnabled());QCOMPARE(hide->text(),QString("Hide"));}
        if(!managed && surface.startsWith('A') && surface!="A12") {
            QVERIFY(menu.actions().indexOf(native["copy"])<menu.actions().indexOf(native["cut"]));
            QVERIFY(menu.actions().indexOf(native["rename"])<menu.actions().indexOf(native["compress"]));
            QVERIFY(menu.actions().indexOf(native["compress"])<menu.actions().indexOf(native["movetotrash"]));
            QCOMPARE(native["duplicate"]->text(),QString("Duplicate Here"));
        }
    }
    void managedShortcutIdentity() {
        QTemporaryDir dir;QVERIFY(dir.isValid());
        KFileItemList items;
        for(const auto &id:QStringList{"ThisPC","Home","Trash","Settings"}) {
            const auto path=dir.filePath("org.winix.Desktop."+id+".desktop");
            QFile file(path);QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("[Desktop Entry]\nType=Application\nName=Customized display name\nExec=true\n");file.close();
            const KFileItem item(QUrl::fromLocalFile(path));
            QVERIFY(managedDesktopShortcuts({item}));items.append(item);
        }
        QVERIFY(managedDesktopShortcuts(items));
        QVERIFY(!managedDesktopShortcuts({}));
        QFile ordinary(dir.filePath("Settings.desktop"));QVERIFY(ordinary.open(QIODevice::WriteOnly));
        ordinary.write("[Desktop Entry]\nType=Application\nName=Settings\nExec=systemsettings\n");ordinary.close();
        items.append(KFileItem(QUrl::fromLocalFile(ordinary.fileName())));
        QVERIFY(!managedDesktopShortcuts(items));
        QVERIFY(!managedDesktopShortcuts({KFileItem(QUrl("trash:/org.winix.Desktop.Home.desktop"))}));
    }
    void providerLabels_data() {
        QTest::addColumn<QString>("language");
        for(const auto &language:QStringList{"en_US","fr","ar"})QTest::newRow(qPrintable(language))<<language;
    }
    void providerLabels() {
        QFETCH(QString,language);
        const auto languages=KLocalizedString::languages();KLocalizedString::setLanguages({language});
        QMenu menu;
        const QStringList labels{
            i18nd("kio6_activities","Activities"),
            i18ndc("dolphin","@action:inmenu","Move to New Folder"),
            i18ndc("dolphin","@action:inmenu","Move to New Folder…"),
            i18ndc("gwenview","@action:inmenu Start a slideshow Dolphin context menu","Start a Slideshow"),
            i18ndc("gwenview","@action:inmenu Start a slideshow Dolphin context menu","Start a Slideshow with selected images")};
        for(const auto &label:labels)menu.addAction('&'+label+"\tCtrl+K");
        auto *properties=menu.addAction("Properties");properties->setObjectName("properties");
        arrangeItemMenu(menu,"A3");QCOMPARE(menu.actions(),QList<QAction *>{properties});
        KLocalizedString::setLanguages(languages);
    }
    void serviceContainersAndScope() {
        QMenu menu;
        auto *container=menu.addMenu("Actions");
        auto *removed=container->addAction("Move to New Folder…");
        container->addAction("Copy To")->setObjectName("copyTo_submenu");
        container->addAction("Move To")->setObjectName("moveTo_submenu");
        container->addSeparator();
        auto *retained=container->addAction("Valid extension");
        auto *empty=menu.addMenu("More actions");empty->addAction("Start a Slideshow");
        auto *tags=menu.addMenu("Assign Tags");tags->menuAction()->setProperty("winixdesktop.command","assign tags");
        auto *createTag=tags->addAction("Create New...");
        auto *applications=menu.addMenu("Open with");applications->menuAction()->setObjectName("openWith_submenu");
        auto *application=applications->addAction("Activities");
        arrangeItemMenu(menu,"A2");
        QCOMPARE(container->actions(),QList<QAction *>{retained});
        QVERIFY(!menu.actions().contains(empty->menuAction()));
        QVERIFY(tags->actions().contains(createTag));QVERIFY(applications->actions().contains(application));
        QSignalSpy callback(removed,&QAction::triggered);removed->trigger();QCOMPARE(callback.size(),1);
        QMenu background;auto *create=background.addAction("Create New");auto *paste=background.addAction("Paste");
        arrangeItemMenu(background,"A1");QVERIFY(background.actions().contains(create));QVERIFY(background.actions().contains(paste));
    }
    void serviceIconDoesNotBecomeHostCommand() {
        QMenu menu;
        auto *service=menu.addAction(QIcon::fromTheme("utilities-terminal"),"Run In Konsole");service->setObjectName("menuaction");
        auto *terminal=menu.addAction("Open in Terminal");terminal->setProperty("winixdesktop.command","open terminal");
        QSignalSpy callback(service,&QAction::triggered);
        arrangeItemMenu(menu,"A2");
        QVERIFY(menu.actions().contains(service));QVERIFY(!menu.actions().contains(terminal));
        service->trigger();QCOMPARE(callback.size(),1);QCOMPARE(service->text(),QStringLiteral("Run In Konsole"));
    }
    void nativeCallbacksAndState() {
        QAction copy,rename,unknown,properties;
        copy.setObjectName("copy");copy.setText("&Copy");copy.setEnabled(false);
        rename.setObjectName("rename");rename.setText("Rename…");rename.setCheckable(true);rename.setChecked(true);
        unknown.setText("Third party action");properties.setObjectName("properties");properties.setText("Properties");
        QSignalSpy triggered(&copy,&QAction::triggered);
        {
            QMenu menu;menu.addActions({&properties,&unknown,&rename,&copy});
            arrangeItemMenu(menu,"A2");
            QVERIFY(menu.actions().indexOf(&copy)<menu.actions().indexOf(&rename));
            QCOMPARE(menu.actions().last(),&properties);
            QVERIFY(menu.actions().contains(&unknown));QVERIFY(rename.isChecked());QVERIFY(!copy.isEnabled());
            copy.setEnabled(true);copy.trigger();QCOMPARE(triggered.size(),1);
            copy.setText("Native updated label");QCOMPARE(copy.text(),QString("Copy"));
        }
        QCOMPARE(copy.text(),QString("Native updated label"));QCOMPARE(rename.text(),QString("Rename…"));
    }
    void nativeProviderWidgetsAreNeverRecreated() {
        QMenu menu;
        auto *properties=menu.addAction("Properties");properties->setObjectName("properties");
        NativeWidgetAction first(&menu),second(&menu);
        first.setText("First provider");second.setText("Second provider");
        menu.addAction(&first);
        auto *copy=menu.addAction("Copy");copy->setObjectName("copy");
        menu.addAction(&second);
        auto *cut=menu.addAction("Cut");cut->setObjectName("cut");
        QCOMPARE(first.created,1);QCOMPARE(second.created,1);
        const QPointer<QPushButton> original=first.button;
        first.setEnabled(false);
        arrangeItemMenu(menu,"A2");
        QCOMPARE(first.created,1);QCOMPARE(first.released,0);
        QCOMPARE(second.created,1);QCOMPARE(second.released,0);
        QCOMPARE(first.button,original);QVERIFY(!first.button->isEnabled());
        QVERIFY(menu.actions().indexOf(copy)<menu.actions().indexOf(cut));
        QVERIFY(menu.actions().indexOf(&first)<menu.actions().indexOf(&second));
        QCOMPARE(menu.actions().last(),properties);
        QSignalSpy triggered(&first,&QAction::triggered);
        first.setEnabled(true);first.button->click();QCOMPARE(triggered.size(),1);
    }
    void dropRetainsActionIdentity() {
        QAction copy,move,link,cancel,extra;
        copy.setData(QVariant::fromValue(Qt::CopyAction));move.setData(QVariant::fromValue(Qt::MoveAction));link.setData(QVariant::fromValue(Qt::LinkAction));
        cancel.setIcon(QIcon::fromTheme("process-stop"));cancel.setProperty("winixdesktop.command","cancel");extra.setText("Native extra");
        QMenu menu;menu.addActions({&move,&copy,&link,&extra,&cancel});
        arrangeItemMenu(menu,"F1");
        QCOMPARE(menu.actions().first(),&copy);QCOMPARE(menu.actions().at(1),&move);QVERIFY(menu.actions().contains(&extra));QCOMPARE(menu.actions().last(),&cancel);
        QSignalSpy activated(&menu,&QMenu::triggered);copy.trigger();QCOMPARE(activated.size(),1);QCOMPARE(activated.first().first().value<QAction *>(),&copy);
    }
    void creationCollisionAndContents() {
        QTemporaryDir dir;QVERIFY(dir.isValid());
        QFile original(dir.filePath("New Text Document.txt"));QVERIFY(original.open(QIODevice::WriteOnly));original.write("preserve\n");original.close();
        QString error;QList<QUrl> completed;
        for(int i=0;i<2;++i) {
            auto *create=new DefaultItemCreation(QUrl::fromLocalFile(dir.path()),"New Text Document.txt",":/winixdesktop/templates/blank.docx",this);
            create->completed=[&](const QUrl &url){completed.append(url);};create->failed=[&](const QString &message){error=message;};create->start();
        }
        QTRY_COMPARE_WITH_TIMEOUT(completed.size(),2,10000);QVERIFY2(error.isEmpty(),qPrintable(error));QVERIFY(completed[0]!=completed[1]);
        QFile source(":/winixdesktop/templates/blank.docx");QVERIFY(source.open(QIODevice::ReadOnly));const auto expected=source.readAll();
        for(const auto &url:completed){QFile file(url.toLocalFile());QVERIFY(file.open(QIODevice::ReadOnly));QCOMPARE(file.readAll(),expected);}
        QVERIFY(original.open(QIODevice::ReadOnly));QCOMPARE(original.readAll(),QByteArray("preserve\n"));
    }
    void sameFolderNamesAndConcurrency() {
        QTemporaryDir dir;QVERIFY(dir.isValid());
        QFile file(dir.filePath("a.tar.gz"));QVERIFY(file.open(QIODevice::WriteOnly));file.write("copy contents\n");file.close();
        const auto source=QUrl::fromLocalFile(file.fileName()),dest=QUrl::fromLocalFile(dir.path());
        QList<KIO::CopyJob *> jobs;int done=0;QStringList errors;
        for(int i=0;i<3;++i) {
            auto *job=KIO::copy(source,dest,KIO::HideProgressInfo);job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingDisabled,nullptr));
            configureSameFolderPaste(*job,nullptr);connect(job,&KJob::result,this,[&](KJob *j){++done;if(j->error())errors.append(j->errorString());});jobs.append(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(done,3,10000);QVERIFY2(errors.isEmpty(),qPrintable(errors.join('\n')));
        for(const auto &name:{"a.tar - Copy.gz","a.tar - Copy (2).gz","a.tar - Copy (3).gz"}) {
            QFile result(dir.filePath(name));QVERIFY2(result.open(QIODevice::ReadOnly),name);QCOMPARE(result.readAll(),QByteArray("copy contents\n"));
        }
        QVERIFY(file.open(QIODevice::ReadOnly));QCOMPARE(file.readAll(),QByteArray("copy contents\n"));
    }
};
QTEST_MAIN(ExperienceTest)
#include "experience-test.moc"
