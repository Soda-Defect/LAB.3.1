#ifndef BENCHMARKCHART_H
#define BENCHMARKCHART_H

#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include "benchmark/Benchmark.h"

class BenchmarkChart : public QWidget {
    DynamicArray<BenchmarkRow> rows_;

  public:
    explicit BenchmarkChart(QWidget *p = nullptr) : QWidget(p) {
        setMinimumHeight(280);
    }
    void SetRows(const DynamicArray<BenchmarkRow> &r) {
        rows_ = r;
        update();
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#ffffff"));
        if (rows_.is_empty()) {
            p.drawText(rect(), Qt::AlignCenter,
                       "После запуска здесь появится график времени от числа узлов");
            return;
        }
        const QColor colors[] = {QColor("#2563eb"), QColor("#dc2626"), QColor("#16a34a"),
                                 QColor("#9333ea"), QColor("#ea580c"), QColor("#0891b2")};
        const char *labels[] = {"build", "find", "reduce", "map", "where", "balance"};
        for (int i = 0; i < 6; ++i) {
            p.setPen(QPen(colors[i], 3));
            const int x = 75 + (i % 3) * 160, y = 18 + (i / 3) * 20;
            p.drawLine(x, y, x + 20, y);
            p.setPen(Qt::black);
            p.drawText(x + 26, y + 4, labels[i]);
        }
        const QRectF box(75, 65, width() - 105, height() - 110);
        double maxY = 0.001, minX = 100, maxX = 0;
        for (int i = 0; i < rows_.GetSize(); ++i) {
            const auto &r = rows_[i];
            minX = std::min(minX, std::log10(r.count));
            maxX = std::max(maxX, std::log10(r.count));
            for (double v : {r.build, r.find, r.reduce, r.map, r.where, r.balance})
                maxY = std::max(maxY, v);
        }
        if (maxX == minX) {
            minX -= 0.1;
            maxX += 0.1;
        }
        maxY *= 1.12;
        p.setPen(QPen(QColor("#e2e8f0"), 1));
        for (int i = 0; i <= 4; ++i) {
            double y = box.bottom() - box.height() * i / 4;
            p.drawLine(QPointF(box.left(), y), QPointF(box.right(), y));
            p.setPen(Qt::black);
            p.drawText(QRectF(0, y - 10, 68, 20), Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(maxY * i / 4, 'g', 4));
            p.setPen(QPen(QColor("#e2e8f0"), 1));
        }
        p.setPen(Qt::black);
        p.drawText(4, 60, "мс");
        p.drawText(QRectF(box.left(), height() - 25, box.width(), 20), Qt::AlignCenter,
                   "Число узлов (логарифмическая шкала)");
        for (int series = 0; series < 6; ++series) {
            QPainterPath path;
            for (int i = 0; i < rows_.GetSize(); ++i) {
                const auto &r = rows_[i];
                double values[] = {r.build, r.find, r.reduce, r.map, r.where, r.balance};
                QPointF point(box.left() +
                                  (std::log10(r.count) - minX) / (maxX - minX) * box.width(),
                              box.bottom() - values[series] / maxY * box.height());
                if (i == 0)
                    path.moveTo(point);
                else
                    path.lineTo(point);
                p.setPen(QPen(colors[series], 2));
                p.setBrush(colors[series]);
                p.drawEllipse(point, 3, 3);
                if (series == 0) {
                    p.setPen(Qt::black);
                    p.drawText(QRectF(point.x() - 45, box.bottom() + 5, 90, 18), Qt::AlignCenter,
                               QString::number(r.count));
                }
            }
            p.setPen(QPen(colors[series], 2));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }
    }
};

#endif