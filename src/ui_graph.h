#pragma once

#include "ui_canvas.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace lab::ui {

inline double number(const QLineEdit* field) {
    bool valid = false;
    double value = field->text().replace(',', '.').toDouble(&valid);
    if (!valid) throw std::invalid_argument("Введите вес числом.");
    return value;
}

// Поля не исправляют неверный ввод молча. Все ограничения графа проверяет библиотека.
class NewGraph final : public QDialog {
public:
    explicit NewGraph(Graph<double>& graph, QWidget* parent) : QDialog(parent), graph_(graph) {
        setWindowTitle("Новый граф");
        setMinimumWidth(420);
        QFormLayout* form = new QFormLayout(this);
        form->setContentsMargins(22, 22, 22, 22);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        topology->addItems({"Без рёбер", "Цепь", "Звезда", "Полный", "Случайный"});
        form->addRow("Топология", topology);
        form->addRow(QString("Вершины (0–%1)").arg(maxVertices), vertices);
        form->addRow("Рёбра", edges);
        form->addRow("Зерно (seed)", seed);
        form->addRow("Минимальный вес", low);
        form->addRow("Максимальный вес", high);
        form->addRow(new QLabel("Новый граф заменит текущий."));
        error->setWordWrap(true);
        error->setStyleSheet("color:#b53624");
        form->addRow(error);
        QDialogButtonBox* buttons = new QDialogButtonBox;
        buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
        create = buttons->addButton("Создать", QDialogButtonBox::AcceptRole);
        create->setObjectName("primary");
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, &NewGraph::submit);
        connect(topology, &QComboBox::currentTextChanged, this, &NewGraph::updateFields);
        updateFields();
    }

    QComboBox* topology = new QComboBox;
    QLineEdit* vertices = new QLineEdit("6");
    QLineEdit* edges = new QLineEdit("7");
    QLineEdit* seed = new QLineEdit("42");
    QLineEdit* low = new QLineEdit("0");
    QLineEdit* high = new QLineEdit("9");
    QLabel* error = new QLabel;

    QPushButton* create;

private:
    Graph<double>& graph_;

    void submit() {
        try {
            bool valid = false;
            int n = vertices->text().toInt(&valid);
            if (!valid) throw std::invalid_argument("Число вершин должно быть целым.");
            if (!topology->currentIndex()) {
                graph_ = Graph<double>(n);
            } else {
                const Topology types[] = {Topology::Chain, Topology::Star, Topology::Complete, Topology::Random};
                Topology type = types[topology->currentIndex() - 1];
                int m = type == Topology::Random ? edges->text().toInt(&valid) : -1;
                if (!valid) throw std::invalid_argument("Число рёбер должно быть целым.");
                unsigned start = seed->text().toUInt(&valid);
                if (!valid) throw std::invalid_argument("Зерно должно быть целым от 0 до 4294967295.");
                graph_ = generate<double>({type, n, m, start, number(low), number(high)});
            }
            accept();
        } catch (const std::exception& e) {
            error->setText(QString::fromUtf8(e.what()));
        }
    }

    void updateFields() {
        bool automatic = topology->currentIndex() != 0;
        edges->setEnabled(topology->currentIndex() == 4);
        seed->setEnabled(automatic);
        low->setEnabled(automatic);
        high->setEnabled(automatic);
        error->clear();
    }
};

// Не создаём сотни тысяч абзацев Qt для полного графа. Разбиваем список по первому концу.
class InputData final : public QWidget {
public:
    explicit InputData(const Graph<double>& graph) : graph_(graph) {
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(page_);
        layout->addWidget(text_);
        text_->setReadOnly(true);
        page_->setPrefix("Группа вершин по 8 номеров, страница ");
        connect(page_, qOverload<int>(&QSpinBox::valueChanged), this, &InputData::showPage);
    }

    QString text() const { return text_->toPlainText(); }

    void refresh() {
        bool paged = graph_.edgeCount() > 3000;
        page_->setVisible(paged);
        if (!paged) {
            text_->setPlainText(QString::fromStdString(describeGraph(graph_)));
            return;
        }
        page_->setRange(1, (graph_.size() + 7) / 8);
        page_->setSuffix(QString(" из %1").arg(page_->maximum()));
        page_->setValue(1);
        showPage();
    }

private:
    const Graph<double>& graph_;
    QPlainTextEdit* text_ = new QPlainTextEdit;
    QSpinBox* page_ = new QSpinBox;

    void showPage() {
        QString text = "Каждая пара показана один раз, у меньшего номера.\n";
        int start = 8 * (page_->value() - 1);
        for (int u = start; u < start + 8 && u < graph_.size(); ++u) {
            const Sequence<Edge<double>>& edges = graph_.neighbors(u);
            text += QString("\nВершина %1, соседей %2\n").arg(name(u)).arg(edges.GetLength());
            for (int i = 0; i < edges.GetLength(); ++i) {
                const Edge<double>& edge = edges[i];
                if (u < edge.to)
                    text += name(u) + " — " + name(edge.to) + "    " + QString::number(edge.weight, 'g', 17) + "\n";
            }
        }
        text_->setPlainText(text);
    }
};

} // namespace lab::ui
