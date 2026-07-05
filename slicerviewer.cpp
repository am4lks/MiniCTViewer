#include "slicerviewer.h"

void SlicerViewer::clearAnnotations() {
    if (m_currentLine) { m_scene->removeItem(m_currentLine); delete m_currentLine; m_currentLine = nullptr; }
    if (m_textItem) { m_scene->removeItem(m_textItem); delete m_textItem; m_textItem = nullptr; }
}

void SlicerViewer::setToolMode(ToolMode mode) {
    m_mode = mode;
    if (m_mode == PanZoom) {
        setDragMode(QGraphicsView::ScrollHandDrag);
    } else {
        setDragMode(QGraphicsView::NoDrag);
    }
}

void SlicerViewer::setPixmap(const QPixmap &pixmap) {
    m_pixmapItem->setPixmap(pixmap);
    m_scene->setSceneRect(m_pixmapItem->boundingRect());
}

SlicerViewer::SlicerViewer(QWidget *parent) : QGraphicsView(parent), m_mode(PanZoom), m_currentLine(nullptr), m_textItem(nullptr) {
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    m_pixmapItem = m_scene->addPixmap(QPixmap());

    // Performance optimizations for real-time redrawing
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setRenderHint(QPainter::Antialiasing, true);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);

    setToolMode(m_mode);
}

void SlicerViewer::wheelEvent(QWheelEvent *event) {
    double scaleFactor = 1.15;
    if (event->angleDelta().y() < 0) {
        scaleFactor = 1.0 / scaleFactor;
    }
    scale(scaleFactor, scaleFactor);
}

void SlicerViewer::mousePressEvent(QMouseEvent *event) {
    if (m_mode == DrawLine && event->button() == Qt::LeftButton) {
        clearAnnotations();
        m_startPoint = mapToScene(event->pos());

        QPen pen(Qt::cyan, 2);
        m_currentLine = m_scene->addLine(QLineF(m_startPoint, m_startPoint), pen);

        m_textItem = m_scene->addSimpleText("");
        m_textItem->setBrush(Qt::cyan);
        m_textItem->setPos(m_startPoint + QPointF(10, 10));
    } else {
        QGraphicsView::mousePressEvent(event);
    }
}

void SlicerViewer::mouseReleaseEvent(QMouseEvent *event) {
    if (m_mode == DrawLine) {
        // Finished drawing line
    } else {
        QGraphicsView::mouseReleaseEvent(event);
    }
}

void SlicerViewer::mouseMoveEvent(QMouseEvent *event) {
    if (m_mode == DrawLine && m_currentLine && (event->buttons() & Qt::LeftButton)) {
        QPointF currentPoint = mapToScene(event->pos());
        m_currentLine->setLine(QLineF(m_startPoint, currentPoint));

        // Calculate Euclidean distance
        double dx = currentPoint.x() - m_startPoint.x();
        double dy = currentPoint.y() - m_startPoint.y();
        double distance = std::sqrt(dx * dx + dy * dy);

        m_textItem->setText(QString("%1 px").arg(distance, 0, 'f', 1));
        m_textItem->setPos(currentPoint + QPointF(10, -15));

        emit measurementChanged(distance);
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }
}
