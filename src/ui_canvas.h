#pragma once

#include "application.h"

#include <QPainter>
#include <QWidget>
#include <cmath>

namespace lab::ui {

inline QString name(int id) {
    return QString::fromStdString(vertexName(id));
}

// Окно владеет графом. Рисунок хранит только номера вершин текущего ответа.
class Canvas final : public QWidget {
public:
    explicit Canvas(const Graph<double>& graph) : graph_(graph) {
        setMinimumSize(420, 190);
    }

    bool hasDrawing() const {
        return graph_.size() > 0 && graph_.size() <= vertexLimit && graph_.edgeCount() <= edgeLimit;
    }

    void highlight(const DynamicArray<int>& path, const DynamicArray<int>& labels) {
        path_ = path;
        labels_ = labels;
        update();
    }

private:
    static constexpr int vertexLimit = 12;
    static constexpr int edgeLimit = 24;
    const Graph<double>& graph_;
    DynamicArray<int> path_;
    DynamicArray<int> labels_;

    QPointF point(int v) const {
        // Для сквозного примера размещаем D справа от треугольника ABC.
        if (graph_.size() == 4) {
            const QPointF positions[] = {{.14, .72}, {.38, .22}, {.62, .72}, {.86, .45}};
            return {positions[v].x() * width(), positions[v].y() * height()};
        }
        if (graph_.size() == 1) return {width() / 2.0, height() / 2.0};
        const double pi = std::acos(-1.0);
        const double angle = 2 * pi * v / graph_.size() - (graph_.size() == 2 ? pi : pi / 2);
        return {width() / 2.0 + (width() * .41 - 12) * std::cos(angle),
                height() / 2.0 + (height() * .45 - 22) * std::sin(angle)};
    }

    bool onPath(int u, int v = -1) const {
        for (int i = 0; i < path_.GetSize(); ++i) {
            if (path_[i] != u) continue;
            return v == -1 || (i > 0 && path_[i - 1] == v)
                   || (i + 1 < path_.GetSize() && path_[i + 1] == v);
        }
        return false;
    }

    QColor color(int u, int v = -1) const {
        if (labels_.GetSize() != 0) {
            return QColor::fromHsv((172 + 137 * labels_[u]) % 360, 185, 143);
        }
        return onPath(u, v) ? QColor("#057e75") : QColor("#91a4b9");
    }

    // На пересечении нескольких рёбер сдвигаем подписи вдоль отрезка.
    QRectF labelPosition(int u, int v, int width, const QRectF used[], int count) const {
        const double locations[] = {.5, .37, .63, .28, .72, .18, .82};
        QRectF box(0, 0, width, 22);
        for (double t : locations) {
            box.moveCenter(point(u) * t + point(v) * (1 - t));
            bool free = true;
            for (int i = 0; i < count; ++i) {
                if (box.intersects(used[i])) free = false;
            }
            if (free) return box;
        }
        box.moveCenter((point(u) + point(v)) * .5);
        return box;
    }

    void drawEdges(QPainter& painter, int radius) const {
        QRectF used[vertexLimit + edgeLimit];
        int count = 0;
        for (int v = 0; v < graph_.size(); ++v) {
            used[count] = QRectF(0, 0, 2 * radius, 2 * radius);
            used[count++].moveCenter(point(v));
        }
        // Сначала проводим линии под всеми подписями.
        for (int pass = 0; pass < 2; ++pass) {
            for (int u = 0; u < graph_.size(); ++u) {
                const MutableArraySequence<Edge<double>>& edges = graph_.neighbors(u);
                for (int i = 0; i < edges.GetLength(); ++i) {
                    const Edge<double>& edge = edges[i];
                    int v = edge.to;
                    if (u >= v) continue;
                    if (!pass) {
                        painter.setPen(QPen(color(u, v), onPath(u, v) ? 5 : 2));
                        painter.drawLine(point(u), point(v));
                    } else {
                        QString text = QString::number(edge.weight, 'g', 4);
                        int size = painter.fontMetrics().horizontalAdvance(text) + 16;
                        QRectF box = labelPosition(u, v, size, used, count);
                        used[count++] = box;
                        painter.setBrush(Qt::white);
                        painter.setPen(QPen(color(u, v), 1.2));
                        painter.drawRoundedRect(box, 6, 6);
                        painter.setPen(QColor("#14344d"));
                        painter.drawText(box, Qt::AlignCenter, text);
                    }
                }
            }
        }
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor("#f6f9fc"));
        painter.setPen(QPen(QColor("#dae4ed"), 1.4));
        for (int x = 10; x < width(); x += 22)
            for (int y = 10; y < height(); y += 22) painter.drawPoint(x, y);

        painter.setPen(QColor("#426076"));
        if (graph_.size() == 0) {
            painter.drawText(rect(), Qt::AlignCenter, "Граф пуст. Создайте граф с вершинами.");
            return;
        }
        if (!hasDrawing()) {
            painter.drawText(rect(), Qt::AlignCenter,
                "Схема доступна до 12 вершин и 24 рёбер.\nПолный список есть в «Исходных данных».");
            return;
        }

        QFont font = painter.font();
        font.setPixelSize(13);
        font.setBold(true);
        painter.setFont(font);
        const int radius = graph_.size() <= 6 ? 21 : 15;
        drawEdges(painter, radius);
        font.setPixelSize(16);
        painter.setFont(font);
        for (int u = 0; u < graph_.size(); ++u) {
            QPointF center = point(u);
            bool active = onPath(u) || labels_.GetSize() != 0;
            painter.setBrush(active ? color(u) : QColor(Qt::white));
            painter.setPen(QPen(color(u), 2));
            painter.drawEllipse(center, radius, radius);
            painter.setPen(active ? QColor(Qt::white) : QColor("#14344d"));
            painter.drawText(QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2),
                             Qt::AlignCenter, name(u));
        }
    }
};

} // namespace lab::ui
