#include "ui_graph.h"

#include <QApplication>
#include <QFileDialog>
#include <QScreen>
#include <QStyle>
#include <QTabWidget>
#include <limits>
#include <sstream>

namespace lab::ui {

const char* style = R"(
    QWidget { color: #14344d; font-size: 14px; }
    QWidget#window, QDialog { background: #ecf1f5; }
    QWidget#panel { background: white; border-radius: 12px; }
    QLabel#title { font-size: 23px; font-weight: bold; }
    QLabel#heading { font-size: 17px; font-weight: bold; }
    QLabel#detail { color: #506c81; }
    QLabel#answer { color: #006d69; font-size: 18px; font-weight: bold; }
    QLineEdit, QPushButton {
        background: white; border: 1px solid #bdd0dc; border-radius: 6px;
        min-height: 30px; padding: 1px 8px;
    }
    QComboBox, QSpinBox { min-height: 28px; }
    QLineEdit:focus, QPushButton:focus { border-color: #078b81; }
    QPushButton { font-weight: bold; }
    QPushButton:hover { background: #edf8f7; border-color: #078b81; }
    QPushButton:pressed { background: #d3efea; }
    QPushButton#primary { background: #006d69; color: white; border: 1px solid #006d69; }
    QPushButton#primary:hover { background: #008680; }
    QPushButton:disabled, QLineEdit:disabled { color: #7990a1; background: #f3f6f9; }
    QTabWidget::pane { border: 0; border-top: 1px solid #c4d9e1; }
    QTabBar::tab { background: white; padding: 9px 13px; color: #426076; }
    QTabBar::tab:selected { color: #006d69; border-bottom: 3px solid #006d69; }
    QPlainTextEdit { background: white; border: none; padding: 5px; selection-background-color: #006d69; }
)";

QLabel* label(const QString& text, const char* role = "detail") {
    QLabel* item = new QLabel(text);
    item->setObjectName(role);
    return item;
}

QVBoxLayout* panel(QBoxLayout* parent, int stretch = 0) {
    QWidget* box = new QWidget;
    box->setObjectName("panel");
    parent->addWidget(box, stretch);
    QVBoxLayout* layout = new QVBoxLayout(box);
    layout->setContentsMargins(17, 15, 17, 15);
    layout->setSpacing(9);
    return layout;
}

class Window final : public QWidget {
public:
    Window() {
        setObjectName("window");
        setWindowTitle("ЛР 3. Алгоритмы на графах");
        QVBoxLayout* page = new QVBoxLayout(this);
        page->setContentsMargins(20, 15, 20, 12);
        page->setSpacing(12);
        QHBoxLayout* header = new QHBoxLayout;
        page->addLayout(header);
        header->addWidget(label("Алгоритмы на графах", "title"));
        header->addSpacing(14);
        header->addWidget(stats_);
        header->addStretch();
        header->addWidget(button("Вернуть пример", &Window::example));
        header->addWidget(button("Создать граф…", &Window::create));

        QHBoxLayout* columns = new QHBoxLayout;
        page->addLayout(columns, 1);
        columns->setSpacing(14);
        QVBoxLayout* sidebar = panel(columns);
        controls(sidebar);
        sidebar->parentWidget()->setFixedWidth(334);

        QVBoxLayout* workspace = panel(columns, 1);
        workspace->addWidget(answer_);
        workspace->addWidget(canvas_, 3);
        workspace->addWidget(tabs_, 2);
        tabs_->addTab(result_, "Результат");
        tabs_->addTab(steps_, "Шаги");
        tabs_->addTab(data_, "Исходные данные");
        tabs_->addTab(check_, "Проверка");
        tabs_->addTab(times_, "Замеры");
        for (QPlainTextEdit* view : {result_, steps_, check_, times_}) view->setReadOnly(true);
        page->addWidget(status_);
        status_->setMinimumHeight(22);
        status_->setWordWrap(true);
        connect(algorithm_, &QComboBox::currentTextChanged, this, &Window::resetResult);
        connect(source_, &QComboBox::currentTextChanged, this, &Window::resetAnalysis);
        connect(target_, &QComboBox::currentTextChanged, this, &Window::resetResult);
        example();
    }

    bool smoke(const QString& file);

private:
    Graph<double> graph_;
    Timing timing_{};
    QLabel* stats_ = label("");
    QLabel* answer_ = label("", "answer");
    QLabel* status_ = label("");
    Canvas* canvas_ = new Canvas(graph_);
    QComboBox* algorithm_ = new QComboBox;
    QComboBox* source_ = new QComboBox;
    QComboBox* target_ = new QComboBox;
    QComboBox* left_ = new QComboBox;
    QComboBox* right_ = new QComboBox;
    QLineEdit* weight_ = new QLineEdit("0");
    QTabWidget* tabs_ = new QTabWidget;
    InputData* data_ = new InputData(graph_);
    QPlainTextEdit* result_ = new QPlainTextEdit;
    QPlainTextEdit* steps_ = new QPlainTextEdit;
    QPlainTextEdit* check_ = new QPlainTextEdit;
    QPlainTextEdit* times_ = new QPlainTextEdit;
    QPushButton* editWeight_ = nullptr;
    QPushButton* csv_ = nullptr;

    // Исключения из библиотеки не должны покидать обработчик события Qt.
    QPushButton* button(const QString& text, void (Window::*action)()) {
        QPushButton* item = new QPushButton(text);
        connect(item, &QPushButton::clicked, this, [this, action] {
            status_->setStyleSheet("");
            status_->clear();
            try {
                (this->*action)();
            } catch (const std::exception& e) {
                status_->setStyleSheet("color:#b53624; font-weight:bold");
                status_->setText(QString::fromUtf8(e.what()));
            }
        });
        return item;
    }

    void controls(QVBoxLayout* layout) {
        layout->addWidget(label("Кратчайший путь", "heading"));
        algorithm_->addItems({"Дейкстра", "Беллман — Форд"});
        layout->addWidget(algorithm_);
        QGridLayout* route = new QGridLayout;
        route->addWidget(label("Источник"), 0, 0);
        route->addWidget(label("Цель"), 0, 1);
        route->addWidget(source_, 1, 0);
        route->addWidget(target_, 1, 1);
        layout->addLayout(route);
        QPushButton* search = button("Найти путь", &Window::search);
        search->setObjectName("primary");
        layout->addWidget(search);
        layout->addWidget(button("Компоненты", &Window::groups));
        layout->addStretch();

        layout->addWidget(label("Изменить ребро", "heading"));
        QGridLayout* edit = new QGridLayout;
        edit->addWidget(label("Конец 1"), 0, 0);
        edit->addWidget(label("Конец 2"), 0, 1);
        edit->addWidget(label("Вес"), 0, 2);
        edit->addWidget(left_, 1, 0);
        edit->addWidget(right_, 1, 1);
        edit->addWidget(weight_, 1, 2);
        edit->addWidget(button("Добавить", &Window::addEdge), 2, 0);
        editWeight_ = button("Изменить", &Window::updateEdge);
        edit->addWidget(editWeight_, 2, 1);
        edit->addWidget(button("Удалить", &Window::deleteEdge), 2, 2);
        layout->addLayout(edit);
        layout->addStretch();

        layout->addWidget(label("Проверка и замеры", "heading"));
        layout->addWidget(label("Оба поиска из одного источника"));
        QHBoxLayout* actions = new QHBoxLayout;
        actions->addWidget(button("Проверить", &Window::verifyGraph));
        actions->addWidget(button("Сравнить", &Window::measure));
        layout->addLayout(actions);
        csv_ = button("Экспорт CSV…", &Window::save);
        layout->addWidget(csv_);
    }

    void resetResult() {
        status_->setStyleSheet("");
        status_->clear();
        answer_->setText("Неориентированный граф");
        canvas_->highlight(DynamicArray<int>(), DynamicArray<int>());
        result_->setPlainText("Выполните поиск пути или определите компоненты.");
        steps_->setPlainText("Сначала запустите алгоритм. Шаги доступны до 12 вершин.");
        tabs_->setCurrentWidget(result_);
    }

    void resetAnalysis() {
        resetResult();
        check_->setPlainText("Нажмите «Проверить», чтобы сверить пути и компоненты.");
        times_->setPlainText("Нажмите «Сравнить», чтобы измерить время двух алгоритмов.");
        csv_->setEnabled(false);
    }

    void changed() {
        resetAnalysis();
        canvas_->setMinimumHeight(canvas_->hasDrawing() ? 190 : 75);
        canvas_->setMaximumHeight(canvas_->hasDrawing() ? QWIDGETSIZE_MAX : 110);
        stats_->setText(QString("Вершин %1     Рёбер %2").arg(graph_.size()).arg(graph_.edgeCount()));
        data_->refresh();
        tabs_->setCurrentWidget(data_);
        status_->setText("Граф обновлён. Можно повторить вычисления.");
    }

    void resetVertices() {
        for (QComboBox* selector : {source_, target_, left_, right_}) {
            selector->blockSignals(true);
            selector->clear();
            for (int i = 0; i < graph_.size(); ++i) selector->addItem(name(i));
            selector->blockSignals(false);
        }
        target_->setCurrentIndex(graph_.size() - 1);
        if (graph_.size() > 1) right_->setCurrentIndex(1);
        changed();
    }

    void example() {
        graph_ = exampleGraph();
        resetVertices();
        algorithm_->setCurrentIndex(0);
        target_->setCurrentIndex(2);
        left_->setCurrentIndex(2);
        right_->setCurrentIndex(3);
        weight_->setText("0");
        search();
    }

    void create() {
        NewGraph dialog(graph_, this);
        if (dialog.exec() == QDialog::Accepted) resetVertices();
    }

    void addEdge() {
        graph_.addEdge(left_->currentIndex(), right_->currentIndex(), number(weight_));
        changed();
    }

    void updateEdge() {
        graph_.setWeight(left_->currentIndex(), right_->currentIndex(), number(weight_));
        changed();
    }

    void deleteEdge() {
        graph_.removeEdge(left_->currentIndex(), right_->currentIndex());
        changed();
    }

    void finish(const std::string& text, const std::ostringstream& trace) {
        QString report = QString::fromStdString(text);
        QString first = report.section('\n', 0, 0);
        bool shortTitle = first.size() <= 45;
        answer_->setText(shortTitle ? first : "Маршрут приведён в результате");
        QString details = report.section('\n', 1).trimmed();
        result_->setPlainText(shortTitle && !details.isEmpty() ? details : report);
        steps_->setPlainText(graph_.size() <= 12 ? QString::fromStdString(trace.str())
                                                 : "Шаги доступны до 12 вершин.");
        tabs_->setCurrentWidget(result_);
    }

    void search() {
        int target = target_->currentIndex();
        Algorithm method = algorithm_->currentIndex() == 0 ? Algorithm::Dijkstra : Algorithm::BellmanFord;
        std::ostringstream trace;
        trace.precision(std::numeric_limits<double>::max_digits10);
        Paths<double> paths = shortestPaths(graph_, source_->currentIndex(), method,
                                           graph_.size() <= 12 ? &trace : nullptr);
        canvas_->highlight(paths.pathTo(target), DynamicArray<int>());
        finish(describePaths(paths, target), trace);
        if (canvas_->hasDrawing()) {
            QString hint = paths.reachable[target] ? "Бирюзовым выделен найденный путь. " : "";
            status_->setText(hint + "Веса на схеме округлены до 4 значащих цифр.");
        }
    }

    void groups() {
        std::ostringstream trace;
        Components parts = components(graph_, graph_.size() <= 12 ? &trace : nullptr);
        canvas_->highlight(DynamicArray<int>(), parts.label);
        finish(describeComponents(parts), trace);
        if (canvas_->hasDrawing())
            status_->setText("Вершины одной компоненты отмечены одним цветом.");
    }

    void verifyGraph() {
        check_->setPlainText(QString::fromStdString(checkGraph(graph_, source_->currentIndex())));
        tabs_->setCurrentWidget(check_);
    }

    void measure() {
        timing_ = compare(graph_, source_->currentIndex(), 9);
        times_->setPlainText(QString::fromStdString(describeTiming(timing_)));
        tabs_->setCurrentWidget(times_);
        csv_->setEnabled(true);
    }

    void save() {
        QString path = QFileDialog::getSaveFileName(this, "Сохранить замеры", "timing.csv", "CSV (*.csv)");
        if (path.isEmpty()) return;
        exportTiming(timing_, path.toStdString());
        status_->setText("Замеры сохранены в " + path);
    }
};

bool Window::smoke(const QString& file) {
    show();
    QApplication::processEvents();
    if (!answer_->text().contains("A → B → C") || !steps_->toPlainText().contains("7")) return false;
    groups();
    if (!result_->toPlainText().contains("{D}")) return false;
    addEdge();
    target_->setCurrentIndex(3);
    algorithm_->setCurrentIndex(1);
    search();
    if (!answer_->text().contains("A → B → C → D")) return false;
    verifyGraph();
    measure();
    if (!csv_->isEnabled()) return false;
    weight_->setText("-1");
    editWeight_->click();
    if (status_->text().isEmpty() || graph_.weight(2, 3) != 0) return false;
    deleteEdge();
    if (csv_->isEnabled()) return false;
    NewGraph dialog(graph_, this);
    dialog.topology->setCurrentIndex(4);
    dialog.edges->setText("16");
    dialog.submit();
    if (dialog.error->text().isEmpty() || graph_.size() != 4) return false;
    dialog.edges->setText("15");
    dialog.submit();
    if (graph_.size() != 6 || graph_.edgeCount() != 15) return false;
    resetVertices();
    graph_ = Graph<double>(0);
    resetVertices();
    groups();
    if (answer_->text().isEmpty()) return false;
    example();
    QApplication::processEvents();
    return grab().save(file);
}

} // namespace lab::ui

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setPalette(app.style()->standardPalette());
    app.setStyleSheet(lab::ui::style);
    lab::ui::Window window;
    if (argc == 3 && QString::fromUtf8(argv[1]) == "--smoke") {
        window.resize(1100, 720);
        return window.smoke(QString::fromUtf8(argv[2])) ? 0 : 1;
    }
    window.resize(QSize(1100, 720).boundedTo(app.primaryScreen()->availableSize() - QSize(24, 50)));
    window.show();
    return app.exec();
}
