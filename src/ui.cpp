#include "ui_graph.h"
#include "ui_smoke.h"

#include <QApplication>
#include <QButtonGroup>
#include <QScreen>
#include <QStyle>
#include <QTabWidget>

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
        connect(&buttons_, &QButtonGroup::idClicked, this, &Window::handleAction);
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
        header->addWidget(button("Вернуть пример", Example));
        header->addWidget(button("Создать граф…", Create));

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
    bool checkExample(const QString& file);
    bool checkEditing(const QString& file);
    bool checkCreation(const QString& file);

    enum Action { Example, Create, Search, Groups, AddEdge, UpdateEdge, DeleteEdge, Verify, Measure, Export };
    Graph<double> graph_;
    Timing timing_{};
    QButtonGroup buttons_;

    // Виджеты после добавления в компоновку принадлежат её окну или панели.
    // Указатели нужны только для чтения и обновления элементов управления.
    QLabel* stats_ = label("");
    QLabel* answer_ = label("", "answer");
    QLabel* status_ = label("");
    Canvas* canvas_ = new Canvas(graph_);
    QComboBox* algorithm_ = new QComboBox;
    QComboBox* source_ = new QComboBox;
    QComboBox* target_ = new QComboBox;
    QComboBox* left_ = new QComboBox;
    QComboBox* right_ = new QComboBox;
    QLineEdit* weight_ = new QLineEdit;
    QTabWidget* tabs_ = new QTabWidget;
    InputData* data_ = new InputData(graph_);
    QPlainTextEdit* result_ = new QPlainTextEdit;
    QPlainTextEdit* steps_ = new QPlainTextEdit;
    QPlainTextEdit* check_ = new QPlainTextEdit;
    QPlainTextEdit* times_ = new QPlainTextEdit;

    QPushButton* button(const QString& text, Action action) {
        QPushButton* item = new QPushButton(text);
        buttons_.addButton(item, action);
        return item;
    }

    // Кнопки вызывают один обработчик. Ошибка ввода остаётся внутри события Qt.
    void handleAction(int action) {
        status_->setStyleSheet("");
        status_->clear();
        try {
            switch (action) {
                case Example: example(); break;
                case Create: create(); break;
                case Search: search(); break;
                case Groups: groups(); break;
                case AddEdge: addEdge(); break;
                case UpdateEdge: updateEdge(); break;
                case DeleteEdge: deleteEdge(); break;
                case Verify: verifyGraph(); break;
                case Measure: measure(); break;
                case Export: save(); break;
            }
        } catch (const std::exception& e) {
            status_->setStyleSheet("color:#b53624; font-weight:bold");
            status_->setText(QString::fromUtf8(e.what()));
        }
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
        QPushButton* search = button("Найти путь", Search);
        search->setObjectName("primary");
        layout->addWidget(search);
        layout->addWidget(button("Компоненты", Groups));
        layout->addStretch();

        layout->addWidget(label("Изменить ребро", "heading"));
        QGridLayout* edit = new QGridLayout;
        edit->addWidget(label("Конец 1"), 0, 0);
        edit->addWidget(label("Конец 2"), 0, 1);
        edit->addWidget(label("Вес"), 0, 2);
        edit->addWidget(left_, 1, 0);
        edit->addWidget(right_, 1, 1);
        edit->addWidget(weight_, 1, 2);
        edit->addWidget(button("Добавить", AddEdge), 2, 0);
        edit->addWidget(button("Изменить", UpdateEdge), 2, 1);
        edit->addWidget(button("Удалить", DeleteEdge), 2, 2);
        layout->addLayout(edit);
        layout->addStretch();

        layout->addWidget(label("Проверка и замеры", "heading"));
        layout->addWidget(label("Два поиска и отдельно обход BFS"));
        QHBoxLayout* actions = new QHBoxLayout;
        actions->addWidget(button("Проверить", Verify));
        actions->addWidget(button("Сравнить", Measure));
        layout->addLayout(actions);
        layout->addWidget(button("Экспорт CSV…", Export));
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
        times_->setPlainText("Нажмите «Сравнить», чтобы измерить оба поиска и отдельно обход BFS.");
        buttons_.button(Export)->setEnabled(false);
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
        weight_->clear();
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

    void finish(const std::string& text, const Trace<double>& trace) {
        QString report = QString::fromStdString(text);
        QString first = report.section('\n', 0, 0);
        bool shortTitle = first.size() <= 45;
        answer_->setText(shortTitle ? first : "Маршрут приведён в результате");
        QString details = report.section('\n', 1).trimmed();
        result_->setPlainText(shortTitle && !details.isEmpty() ? details : report);
        steps_->setPlainText(graph_.size() <= 12 ? QString::fromStdString(describeTrace(trace))
                                                 : "Шаги доступны до 12 вершин.");
        tabs_->setCurrentWidget(result_);
    }

    void search() {
        int target = target_->currentIndex();
        Algorithm method = algorithm_->currentIndex() == 0 ? Algorithm::Dijkstra : Algorithm::BellmanFord;
        Trace<double> trace;
        Paths<double> paths = shortestPaths(graph_, source_->currentIndex(), method,
                                           graph_.size() <= 12 ? &trace : nullptr);
        canvas_->highlight(paths.pathTo(target), DynamicArray<int>());
        finish(describePaths(paths, target), trace);
        if (canvas_->hasDrawing()) {
            QString hint = paths.reachable(target) ? "Бирюзовым выделен найденный путь. " : "";
            status_->setText(hint + "Веса на схеме округлены до 4 значащих цифр.");
        }
    }

    void groups() {
        Trace<double> trace;
        Components parts = components(graph_, graph_.size() <= 12 ? &trace : nullptr);
        canvas_->highlight(DynamicArray<int>(), parts.labels());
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
        buttons_.button(Export)->setEnabled(true);
    }

    void save() {
        QString path = QFileDialog::getSaveFileName(this, "Сохранить замеры", "timing.csv", "CSV (*.csv)");
        if (path.isEmpty()) {
            status_->setText("Сохранение отменено.");
            return;
        }
        exportTiming(timing_, path.toStdString());
        status_->setText("Замеры сохранены в " + path);
    }
};

bool Window::checkExample(const QString& file) {
    if (!snapshot(*this, file)) return false;
    for (int method = 0; method < 2; ++method) {
        algorithm_->setCurrentIndex(method);
        buttons_.button(Search)->click();
        if (!answer_->text().contains("A → B → C") || !answer_->text().endsWith(" 3")) return false;
        if (!steps_->toPlainText().contains("= 3 (было 7)")) return false;
        if (method == 1 && !steps_->toPlainText().contains("Проход")) return false;
    }
    target_->setCurrentIndex(0);
    buttons_.button(Search)->click();
    if (!answer_->text().endsWith(" 0")) return false;
    target_->setCurrentIndex(3);
    buttons_.button(Search)->click();
    if (!answer_->text().contains("нет")) return false;
    buttons_.button(Groups)->click();
    return result_->toPlainText().contains("{D}") && steps_->toPlainText().contains("очеред");
}

bool Window::checkEditing(const QString& file) {
    buttons_.button(AddEdge)->click();
    buttons_.button(Groups)->click();
    if (!result_->toPlainText().contains("{A, B, C, D}")) return false;
    buttons_.button(Search)->click();
    const QString route = answer_->text();
    if (!route.contains("A → B → C → D") || !route.endsWith(" 3")) return false;
    if (!snapshot(*this, file, "connected")) return false;
    buttons_.button(Verify)->click();
    if (tabs_->currentWidget() != check_) return false;
    buttons_.button(Measure)->click();
    if (tabs_->currentWidget() != times_ || !buttons_.button(Export)->isEnabled()) return false;
    if (timing_.componentCount != 1 || timing_.reachable != 4 || !times_->toPlainText().contains("BFS"))
        return false;
    CsvDialogTest csv;
    if (!csv.run(buttons_.button(Export), timing_)) return false;

    tabs_->setCurrentWidget(result_);
    weight_->setText("-1");
    buttons_.button(UpdateEdge)->click();
    if (status_->text().isEmpty() || graph_.weight(2, 3) != 0 || answer_->text() != route) return false;
    if (!buttons_.button(Export)->isEnabled() || !snapshot(*this, file, "error")) return false;
    source_->setCurrentIndex(3);
    if (buttons_.button(Export)->isEnabled() || answer_->text() == route) return false;
    target_->setCurrentIndex(0);
    buttons_.button(Search)->click();
    if (!answer_->text().contains("D → C → B → A") || !answer_->text().endsWith(" 3")) return false;
    buttons_.button(Measure)->click();
    buttons_.button(DeleteEdge)->click();
    if (buttons_.button(Export)->isEnabled() || tabs_->currentWidget() != data_) return false;
    if (answer_->text().contains("D → C") || graph_.hasEdge(2, 3)) return false;
    buttons_.button(Search)->click();
    if (!answer_->text().contains("нет")) return false;

    weight_->setText("1.0000000000000002");
    buttons_.button(AddEdge)->click();
    if (!data_->text().contains(weight_->text())) return false;
    buttons_.button(Search)->click();
    return steps_->toPlainText().contains(weight_->text()) && result_->toPlainText().contains(weight_->text());
}

bool Window::checkCreation(const QString& file) {
    QTimer::singleShot(0, createDenseGraph);
    buttons_.button(Create)->click();
    if (graph_.size() != 6 || graph_.edgeCount() != 15 || !weight_->text().isEmpty()) return false;
    buttons_.button(Search)->click();
    if (!snapshot(*this, file, "dense")) return false;
    QTimer::singleShot(0, createLargeGraph);
    buttons_.button(Create)->click();
    if (graph_.edgeCount() != 4950 || canvas_->hasDrawing() || !data_->text().contains("99")) return false;
    if (!snapshot(*this, file, "large")) return false;
    QSpinBox* page = data_->findChild<QSpinBox*>();
    if (!page || !page->isVisible()) return false;
    page->setValue(page->maximum());
    if (!data_->text().contains("98 — 99")) return false;
    QTimer::singleShot(0, createEmptyGraph);
    buttons_.button(Create)->click();
    buttons_.button(Search)->click();
    if (graph_.size() != 0 || status_->text().isEmpty()) return false;
    buttons_.button(Groups)->click();
    if (!answer_->text().endsWith(" 0") || !snapshot(*this, file, "empty")) return false;
    buttons_.button(Example)->click();
    return answer_->text().contains("A → B → C");
}

bool Window::smoke(const QString& file) {
    show();
    if (!checkExample(file)) return testFailure("Пример и шаги алгоритмов");
    if (!checkEditing(file)) return testFailure("Правки, замер и CSV");
    if (!checkCreation(file)) return testFailure("Создание графа");
    return true;
}

} // namespace lab::ui

int main(int argc, char** argv) {
    const bool smoke = argc == 3 && QString::fromUtf8(argv[1]) == "--smoke";
    if (smoke) QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setPalette(app.style()->standardPalette());
    app.setStyleSheet(lab::ui::style);
    lab::ui::Window window;
    if (smoke) {
        window.resize(1100, 720);
        return window.smoke(QString::fromUtf8(argv[2])) ? 0 : 1;
    }
    window.resize(QSize(1100, 720).boundedTo(app.primaryScreen()->availableSize() - QSize(24, 50)));
    window.show();
    return app.exec();
}
