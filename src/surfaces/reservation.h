#pragma once

#include <QBackingStore>
#include <QObject>
#include <QQmlParserStatus>
#include <QWindow>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Keeps an edge of the monitor free of windows. It is apart from what the person sees, so that the bar and the dock can
// have room for shadows and move without changing the windows. It has nothing to draw, so it does without the graphics
// card, which each window of Qt Quick connects to: that takes 30 ms, in which nothing else of the shell can draw, and
// 12 MiB.
class Reservation : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)
    // The name of a monitor.
    Q_PROPERTY(QString output MEMBER m_output NOTIFY changed REQUIRED)
    Q_PROPERTY(Qt::Edge edge MEMBER m_edge NOTIFY changed REQUIRED)
    Q_PROPERTY(int space MEMBER m_space NOTIFY changed REQUIRED)

public:
    explicit Reservation(QObject *parent = nullptr);

    void classBegin() override {}
    void componentComplete() override;

Q_SIGNALS:
    void changed();

private:
    class Strip : public QWindow
    {
    public:
        Strip();
        void draw();

    protected:
        void exposeEvent(QExposeEvent *event) override;

    private:
        QBackingStore m_store;
    };

    void apply();

    Strip m_strip;
    QString m_output;
    Qt::Edge m_edge = Qt::TopEdge;
    int m_space = 0;
    bool m_complete = false;
};
} // namespace Orla
