#pragma once
#include <QComboBox>
#include <QPainter>

// Native combo-box arrows can draw a square frame over the rounded field.
class ChoiceBox final : public QComboBox {
    void paintEvent(QPaintEvent *event) override {
        QComboBox::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor("#475775"),1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        painter.translate(width()-18,height()/2);
        painter.drawPolyline(QPolygonF{{-4,-2},{0,2},{4,-2}});
    }
};
