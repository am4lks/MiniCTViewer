#ifndef SLICERVIEWER_H
#define SLICERVIEWER_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsLineItem>
#include <QGraphicsSimpleTextItem>
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>

class SlicerViewer : public QGraphicsView {
    Q_OBJECT
public:
    enum ToolMode { PanZoom, DrawLine };

    SlicerViewer(QWidget *parent = nullptr);

    void setPixmap(const QPixmap &pixmap);
    void setToolMode(ToolMode mode);
    void clearAnnotations();

signals:
    void measurementChanged(double pixelDistance);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QGraphicsScene *m_scene;
    QGraphicsPixmapItem *m_pixmapItem;
    ToolMode m_mode;

    QPointF m_startPoint;
    QGraphicsLineItem *m_currentLine;
    QGraphicsSimpleTextItem *m_textItem;
};

#endif // SLICERVIEWER_H
