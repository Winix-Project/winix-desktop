// SPDX-License-Identifier: GPL-2.0-or-later
// Separate Wayland clipboard owner: never serve clipboard data from Plasma's thread.
#include <QApplication>
#include <QDBusConnection>
#include <KSystemClipboard>
#include <KUrlMimeData>
#include <QMimeData>
#include <QTimer>
#include <QWidget>
#include <QDrag>
#include <QMouseEvent>
#include <QPainter>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>
#include <memory>
class DragSource:public QWidget {
public:
    QString path;
    bool dragging=false;
    int presses=0, moves=0, drags=0, lastResult=-1;
    DragSource(){resize(220,100);setWindowTitle("Winix Desktop QA source");}
protected:
    void mousePressEvent(QMouseEvent *event) override {
        ++presses;
        if(event->button()==Qt::LeftButton){m_press=event->position();m_armed=true;event->accept();}
        else QWidget::mousePressEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if(event->button()==Qt::LeftButton)m_armed=false;
        QWidget::mouseReleaseEvent(event);
    }
    void paintEvent(QPaintEvent *) override {QPainter painter(this);painter.fillRect(rect(),QColor("#eeeeee"));painter.setPen(Qt::black);painter.drawText(rect(),Qt::AlignCenter,"Drag the test source");}
    void mouseMoveEvent(QMouseEvent *event) override {
        ++moves;
        if(dragging || !m_armed || !(event->buttons() & Qt::LeftButton)
            || (event->position()-m_press).manhattanLength()<QApplication::startDragDistance())return;
        m_armed=false;dragging=true;++drags;
        auto *mime=new QMimeData;mime->setUrls({QUrl::fromLocalFile(path)});
        auto *drag=new QDrag(this);drag->setMimeData(mime);lastResult=drag->exec(Qt::CopyAction|Qt::MoveAction|Qt::LinkAction,Qt::CopyAction);drag->deleteLater();dragging=false;
    }
private:
    QPointF m_press;
    bool m_armed=false;
};
class ClipboardHelper:public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface","org.winix.Desktop.QAClipboard")
public:
    ClipboardHelper() {KSystemClipboard::instance();}
public Q_SLOTS:
    QString state() {
        const auto *mime=KSystemClipboard::instance()->mimeData(QClipboard::Clipboard);
        QJsonArray urls,kdeUrls,formats;
        if(mime){for(const auto &url:mime->urls())urls.append(url.toString());for(const auto &format:mime->formats())formats.append(format);}
        if(mime)for(const auto &url:KUrlMimeData::urlsFromMimeData(mime,KUrlMimeData::PreferKdeUrls))kdeUrls.append(url.toString());
        return QString::fromUtf8(QJsonDocument(QJsonObject{{"urls",urls},{"kdeUrls",kdeUrls},{"formats",formats},
            {"cut",mime?QString::fromUtf8(mime->data("application/x-kde-cutselection")):QString{}}}).toJson(QJsonDocument::Compact));
    }
    QString text() {const auto *mime=KSystemClipboard::instance()->mimeData(QClipboard::Clipboard);return mime?mime->text():QString{};}
    bool setText(const QString &text) {auto *mime=new QMimeData;mime->setText(text);KSystemClipboard::instance()->setMimeData(mime,QClipboard::Clipboard);return true;}
    bool showDragSource(const QString &source) {dragSource.path=source;dragSource.show();dragSource.raise();return true;}
    bool dragActive() {return dragSource.dragging;}
    bool dragSourceActive() {return dragSource.isActiveWindow();}
    QString dragDiagnostics() {return QString::fromUtf8(QJsonDocument(QJsonObject{
        {"active",dragSource.isActiveWindow()},{"dragging",dragSource.dragging},
        {"presses",dragSource.presses},{"moves",dragSource.moves},{"drags",dragSource.drags},{"lastResult",dragSource.lastResult}
    }).toJson(QJsonDocument::Compact));}
    void hideDragSource() {dragSource.hide();}
    QString dragPoint() {const auto point=dragSource.mapToGlobal(dragSource.rect().center());return QString::fromUtf8(QJsonDocument(QJsonArray{point.x(),point.y()}).toJson(QJsonDocument::Compact));}
    bool setDragWindowPoint(const QString &record) {
        nativePoint=QJsonDocument::fromJson(record.toUtf8()).object();
        return nativePoint.value("point").toArray().size()==2;
    }
    QString dragWindowPoint(const QString &token) {
        return QString::fromUtf8(QJsonDocument(nativePoint.value("token").toString()==token
            ?nativePoint.value("point").toArray():QJsonArray{}).toJson(QJsonDocument::Compact));
    }
    bool seed(const QString &source) {
        auto *clipboard=KSystemClipboard::instance();
        saved=std::make_unique<QMimeData>();
        if(const auto *old=clipboard->mimeData(QClipboard::Clipboard))
            for(const auto &format:old->formats())saved->setData(format,old->data(format));
        auto *mime=new QMimeData;
        mime->setUrls({QUrl::fromLocalFile(source)});
        clipboard->setMimeData(mime,QClipboard::Clipboard);
        return true;
    }
    void restore() {
        if(saved)KSystemClipboard::instance()->setMimeData(saved.release(),QClipboard::Clipboard);
        QTimer::singleShot(1000,qApp,&QCoreApplication::quit);
    }
private:
    DragSource dragSource;
    QJsonObject nativePoint;
    std::unique_ptr<QMimeData> saved;
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    ClipboardHelper helper;
    auto bus=QDBusConnection::sessionBus();
    if(!bus.registerService("org.winix.Desktop.QAClipboard"))return 2;
    bus.registerObject("/Clipboard",&helper,QDBusConnection::ExportAllSlots);
    QTimer::singleShot(300000,&helper,&ClipboardHelper::restore);
    return app.exec();
}
#include "clipboard-helper.moc"
