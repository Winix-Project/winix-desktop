// SPDX-License-Identifier: GPL-2.0-or-later
#include "runtimeplatform.h"
#include <QTest>
#include <QTemporaryFile>
#include <QStandardPaths>
#include <QLibrary>
class RuntimePlatformTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void hostDependencies() {
        const auto shell = QStandardPaths::findExecutable(QStringLiteral("plasmashell"));
        QVERIFY(!shell.isEmpty());
        const auto info = WinixDesktop::Runtime::elfInfo(shell);
        QVERIFY2(info.error.isEmpty(), qPrintable(info.error));
        QString error;
        QVERIFY2(WinixDesktop::Runtime::installedPlasmaAbi(&error) > 0, qPrintable(error));
    }
    void inspectionDoesNotLoadPlasma() {
        QString error;
        QCOMPARE(WinixDesktop::Runtime::loadedPlasmaAbi(&error), 0);
        QVERIFY(error.isEmpty());
    }
    void malformedFiles() {
        QTemporaryFile file;
        QVERIFY(file.open());
        for (const auto &bytes : {QByteArray{}, QByteArray("not ELF"), QByteArray("\177ELF", 4) + QByteArray(60, char(0xff))}) {
            file.resize(0);file.write(bytes);file.flush();
            const auto info = WinixDesktop::Runtime::elfInfo(file.fileName());
            QVERIFY(!info.error.isEmpty());
            QVERIFY(info.needed.isEmpty());
        }
    }
    void detectLoadedSonamesAndRejectMixedFamilies() {
        QLibrary six(QString::fromUtf8(TEST_PLASMA6)), seven(QString::fromUtf8(TEST_PLASMA7));
        QVERIFY2(six.load(), qPrintable(six.errorString()));
        QCOMPARE(WinixDesktop::Runtime::loadedPlasmaAbi(), 6);
        QVERIFY2(seven.load(), qPrintable(seven.errorString()));
        QString error;
        QCOMPARE(WinixDesktop::Runtime::loadedPlasmaAbi(&error), 0);
        QVERIFY(error.contains(QStringLiteral("Multiple")));
        QVERIFY(six.unload());
        QCOMPARE(WinixDesktop::Runtime::loadedPlasmaAbi(), 7);
        QVERIFY(seven.unload());
        QCOMPARE(WinixDesktop::Runtime::loadedPlasmaAbi(), 0);
    }
};
QTEST_GUILESS_MAIN(RuntimePlatformTest)
#include "runtime-platform-test.moc"
