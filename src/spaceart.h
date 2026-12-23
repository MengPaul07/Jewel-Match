#pragma once

#include <QPushButton>
#include <QPainter>

namespace SpaceArt {
void praise(QPainter &p, QRectF bounds, QPointF score, int round, int count, double t);
QPixmap gem(int id);
QPixmap emblem();
void drawGrid(QPainter &p, const QRectF &bounds, int rows, int cols);
void burst(QPainter &p, QPointF center, int side, int id, qreal progress);

class Sky final : public QWidget {
public:
    using QWidget::QWidget;
    void paintEvent(QPaintEvent *) override;
private:
    QPixmap backdrop;
};

class Command final : public QPushButton {
public:
    using QPushButton::QPushButton;
    void paintEvent(QPaintEvent *) override;
};
}
