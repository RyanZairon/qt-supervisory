#include "plotter.h"
#include <QPainter>
#include <QPolygonF>
#include <QDateTime>
#include <algorithm>

Plotter::Plotter(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(200, 150);
}

void Plotter::setData(const QVector<double> &x, const QVector<double> &y)
{
    xs = x;
    ys = y;
    update();
}

void Plotter::clear()
{
    xs.clear();
    ys.clear();
    update();
}

void Plotter::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Qt::white);

    const int left = 50, right = 10, top = 10, bottom = 25;
    QRect area(left, top, width() - left - right, height() - top - bottom);

    p.setPen(Qt::gray);
    p.drawRect(area);

    if (xs.isEmpty() || xs.size() != ys.size()) {
        p.setPen(Qt::darkGray);
        p.drawText(area, Qt::AlignCenter, "Sem dados");
        return;
    }

    double xmin = xs.first(), xmax = xs.last();
    double ymin = *std::min_element(ys.begin(), ys.end());
    double ymax = *std::max_element(ys.begin(), ys.end());
    if (xmax == xmin) xmax = xmin + 1;
    if (ymax == ymin) { ymin -= 1; ymax += 1; }

    QPolygonF poly;
    for (int i = 0; i < xs.size(); i++) {
        double px = area.left() + (xs[i] - xmin) / (xmax - xmin) * area.width();
        double py = area.bottom() - (ys[i] - ymin) / (ymax - ymin) * area.height();
        poly << QPointF(px, py);
    }

    p.setPen(QPen(Qt::blue, 2));
    p.drawPolyline(poly);

    p.setPen(Qt::black);
    p.drawText(0, area.top(), left - 4, 15,
               Qt::AlignRight | Qt::AlignTop, QString::number(ymax, 'f', 1));
    p.drawText(0, area.bottom() - 15, left - 4, 15,
               Qt::AlignRight | Qt::AlignBottom, QString::number(ymin, 'f', 1));
    p.drawText(area.left(), area.bottom() + 4, 100, 18, Qt::AlignLeft,
               QDateTime::fromMSecsSinceEpoch((qint64)xmin).toString("hh:mm:ss"));
    p.drawText(area.right() - 100, area.bottom() + 4, 100, 18, Qt::AlignRight,
               QDateTime::fromMSecsSinceEpoch((qint64)xmax).toString("hh:mm:ss"));
}
