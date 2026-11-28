// SPDX-License-Identifier: GPL-2.0-or-later
#include "menubuilder.h"
#include "menustyle.h"
#include "menuicons.h"
#include <QActionGroup>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
using namespace WinixDesktop;
class MenuTest:public QObject {
    Q_OBJECT
private Q_SLOTS:
    void layoutAndState() {
        QAction paste,undo,personalise,edit,create,view,icons;
        QMenu sourceView,sort,sourceNew,sizes,arrange,align;
        QActionGroup group(this),sizeGroup(this),arrangeGroup(this),alignGroup(this);
        auto *unsorted=sort.addAction("Unsorted");unsorted->setCheckable(true);unsorted->setData(-1);group.addAction(unsorted);
        auto *name=sort.addAction("Name");name->setCheckable(true);name->setData(0);group.addAction(name);
        sourceView.addMenu(&sort);
        QStringList sizeNames{"Tiny","Very Small","Small","Small-Medium","Medium","Large","Huge"};
        for(int i=0;i<sizeNames.size();++i) {
            auto *a=sizes.addAction(sizeNames[i]);a->setCheckable(true);a->setData(i);sizeGroup.addAction(a);
        }
        sourceView.addMenu(&sizes);sourceView.addMenu(&arrange);sourceView.addMenu(&align);
        for(int i=0;i<2;++i) {
            auto *a=arrange.addAction(QString::number(i));a->setData(i);a->setCheckable(true);arrangeGroup.addAction(a);
            a=align.addAction(QString::number(i));a->setData(i);a->setCheckable(true);alignGroup.addAction(a);
        }
        arrange.actions()[1]->setChecked(true);align.actions()[0]->setChecked(true);
        auto *previews=sourceView.addAction("Show Previews");previews->setCheckable(true);
        auto *locked=sourceView.addAction("Locked");locked->setCheckable(true);
        icons.setCheckable(true);icons.setChecked(true);
        view.setMenu(&sourceView);
        auto *folder=sourceNew.addAction(QIcon::fromTheme("folder"),"Folder original");
        auto *plain=sourceNew.addAction(QIcon::fromTheme("text-plain"),"Text original");
        sourceNew.addAction(QIcon::fromTheme("text-html"),"HTML File...");
        auto *urlLink=sourceNew.addAction(QIcon::fromTheme("text-html"),"Link to Location (URL)...");
        create.setMenu(&sourceNew);
        MenuBuilder builder;
        QSignalSpy pasteSpy(&paste,&QAction::triggered),editSpy(&edit,&QAction::triggered),lockedSpy(locked,&QAction::triggered);
        QSignalSpy folderSpy(folder,&QAction::triggered),plainSpy(plain,&QAction::triggered);
        NativeActions native{&view,&paste,&undo,&create,&personalise,&edit,QUrl::fromLocalFile("/tmp")};
        native.showDesktopIcons=&icons;
        auto actions=builder.build(native);
        QStringList labels;
        for(auto *a:actions) labels<< (a->isSeparator()?"|":a->text());
        QCOMPARE(labels,QStringList({"View","Sort by","Refresh","|","Paste","Undo","Open in Terminal","|","New","|","Display settings","Personalise","|","Enter Edit mode"}));
        QCOMPARE(builder.sortMenu(),&sort);
        QStringList viewLabels;
        for(auto *a:builder.viewMenu()->actions()) {viewLabels<< (a->isSeparator()?"|":a->text());QVERIFY(!a->menu());}
        QCOMPARE(viewLabels,sizeNames+QStringList({"|","Arrange Left to Right","Arrange Top to Bottom","|","Align Left","Align Right","|","Show previews","Locked","Show Desktop Icons"}));
        builder.action("view.locked")->trigger();QCOMPARE(lockedSpy.size(),1);QVERIFY(locked->isChecked());
        QSignalSpy sizeSpy(sizes.actions()[6],&QAction::triggered);
        builder.action("view.size.6")->trigger();QCOMPARE(sizeSpy.size(),1);QVERIFY(sizes.actions()[6]->isChecked());
        builder.action("view.size.6")->trigger();QCOMPARE(sizeSpy.size(),2);QVERIFY(builder.action("view.size.6")->isChecked());
        QSignalSpy arrangeSpy(&arrangeGroup,&QActionGroup::triggered),alignSpy(&alignGroup,&QActionGroup::triggered);
        for(int mode=0;mode<2;++mode) {
            const QString id=mode==0?"view.arrange.horizontal":"view.arrange.vertical";
            const int previousAlignment=alignGroup.checkedAction()->data().toInt();
            const int previousAlignCalls=alignSpy.size();
            builder.action(id)->trigger();
            QVERIFY(arrange.actions()[mode]->isChecked());QVERIFY(builder.action(id)->isChecked());
            QCOMPARE(alignGroup.checkedAction()->data().toInt(),previousAlignment);
            QCOMPARE(alignSpy.size(),previousAlignCalls); // Arrange never invokes Align.
            builder.action(id)->trigger();QVERIFY(builder.action(id)->isChecked());
            for(int direction=0;direction<2;++direction) {
                const QString alignId=direction==0?"view.align.left":"view.align.right";
                const int previousArrangeCalls=arrangeSpy.size();
                builder.action(alignId)->trigger();
                QVERIFY(align.actions()[direction]->isChecked());QVERIFY(builder.action(alignId)->isChecked());
                QVERIFY(arrange.actions()[mode]->isChecked());QVERIFY(builder.action(id)->isChecked());
                QCOMPARE(arrangeSpy.size(),previousArrangeCalls); // Align never invokes Arrange.
            }
        }
        QCOMPARE(arrangeSpy.size(),4);QCOMPARE(alignSpy.size(),4);
        arrange.actions()[0]->setEnabled(false);
        QVERIFY(!builder.action("view.arrange.horizontal")->isEnabled());
        QVERIFY(builder.action("view.arrange.vertical")->isEnabled());
        arrange.actions()[0]->setEnabled(true);
        QVERIFY(builder.action("view.arrange.horizontal")->isEnabled());
        QSignalSpy iconsSpy(&icons,&QAction::triggered);
        builder.action("view.icons")->trigger();QCOMPARE(iconsSpy.size(),1);QVERIFY(!icons.isChecked());
        icons.setChecked(true);QVERIFY(builder.action("view.icons")->isChecked());
        builder.action("paste")->trigger();QCOMPARE(pasteSpy.size(),1);
        paste.setEnabled(false);QVERIFY(!builder.action("paste")->isEnabled());
        builder.action("paste")->trigger();QCOMPARE(pasteSpy.size(),1);
        paste.setEnabled(true);QVERIFY(builder.action("paste")->isEnabled());
        builder.action("edit")->trigger();QCOMPARE(editSpy.size(),1);
        int iconCount=0;for(auto *a:actions) if(a->property("winixdesktop.showIcon").toBool())++iconCount;QCOMPARE(iconCount,2);
        auto created=builder.newMenu()->actions();
        QCOMPARE(created[0]->text(),QString("Folder"));QVERIFY(created[1]->isSeparator());
        QCOMPARE(created[2]->text(),QString("Text Document"));
        QCOMPARE(created[3]->text(),QString("Word Document (.docx)"));
        QCOMPARE(created[4]->text(),QString("PowerPoint Presentation (.pptx)"));
        QCOMPARE(created[5]->text(),QString("Excel Worksheet (.xlsx)"));
        QCOMPARE(created.last()->text(),QString("Link to Location (URL)..."));
        QSignalSpy urlSpy(urlLink,&QAction::triggered);created.last()->trigger();QCOMPARE(urlSpy.size(),1);
        QVERIFY(std::none_of(created.cbegin(),created.cend(),[](QAction *a){return a->text()==QLatin1String("HTML File...");}));
        for(auto *a:created)if(!a->isSeparator()) {
            QVERIFY(a->property("winixdesktop.showIcon").toBool());
            QVERIFY(!a->icon().pixmap(16,16).isNull());
        }
        created[0]->trigger();created[2]->trigger();QCOMPARE(folderSpy.size(),1);QCOMPARE(plainSpy.size(),1);
        for(int i=0;i<3;++i)builder.build(native);
        builder.action("paste")->trigger();QCOMPARE(pasteSpy.size(),2); // no repeated connections
    }
    void missingNativeActions() {
        MenuBuilder builder;builder.build({});
        for(const char *id:{"view","sort","refresh","paste","undo","new","personalise","edit","terminal"}) QVERIFY(!builder.action(id)->isEnabled());
    }
    void nativeRefreshLifetimeAndRebinding() {
        MenuBuilder builder;
        NativeActions native;
        auto *refresh=new QAction(this);
        native.refresh=refresh;
        QSignalSpy spy(refresh,&QAction::triggered);
        for(int i=0;i<6;++i)builder.build(native);
        auto *presented=builder.action("refresh");
        QCOMPARE(presented->text(),QString("Refresh"));
        QVERIFY(presented->shortcuts().isEmpty()); // Plasma owns the shortcut.
        presented->trigger();QCOMPARE(spy.size(),1);
        refresh->setEnabled(false);QVERIFY(!presented->isEnabled());
        presented->trigger();QCOMPARE(spy.size(),1);
        refresh->setEnabled(true);QVERIFY(presented->isEnabled());
        presented->trigger();QCOMPARE(spy.size(),2);
        QAction replacement;
        QSignalSpy replacementSpy(&replacement,&QAction::triggered);
        native.refresh=&replacement;
        builder.build(native);
        delete refresh; // A replaced/destroyed model must not disable the new action.
        QVERIFY(presented->isEnabled());
        presented->trigger();QCOMPARE(replacementSpy.size(),1);
        builder.build({});
        QVERIFY(!presented->isEnabled());
        presented->trigger();QCOMPARE(replacementSpy.size(),1);
        auto *temporary=new QAction(this);
        native.refresh=temporary;builder.build(native);
        delete temporary;
        QVERIFY(!presented->isEnabled());
    }
    void templatesAndRendering() {
        QTemporaryDir dir;
        MenuBuilder builder;
        QMenu nativeMenu;QAction native;native.setMenu(&nativeMenu);
        builder.build({nullptr,nullptr,nullptr,&native,nullptr,nullptr,QUrl::fromLocalFile(dir.path())});
        for(const auto &ext:{"docx","pptx","xlsx"}) {
            QFile file(QString(":/winixdesktop/templates/blank.")+ext);QVERIFY(file.open(QIODevice::ReadOnly));QVERIFY(file.size()>100);
        }
        for(const auto &name:{"folder","text-plain","text-x-generic","inode-symlink","application-x-desktop", "emblem-symbolic-link",
                              "application-x-executable","none","system-run","application-vnd.ms-word","application-vnd.ms-powerpoint","application-vnd.ms-excel"}) {
            QVERIFY(QFile::exists(QStringLiteral(":/winixdesktop/icons/")+QLatin1String(name)+QStringLiteral(".svg")));
            QVERIFY(!newItemIcon(QLatin1String(name)).pixmap(16,16).isNull());
        }
        MenuStyle style;
        QMenu popup;popup.addAction("Label\tCtrl+V");popup.addSeparator();popup.addAction("Disabled")->setEnabled(false);
        style.prepare(popup);popup.show();QTest::qWait(30);
        const auto image=popup.grab();QVERIFY(!image.isNull());
        if(auto path=qEnvironmentVariable("WINIX_DESKTOP_SHOTS");!path.isEmpty()) image.save(path+"/menu.png");
        popup.setStyle(nullptr); // stack-owned style must outlive its consumers
    }
};
QTEST_MAIN(MenuTest)
#include "menu-test.moc"
