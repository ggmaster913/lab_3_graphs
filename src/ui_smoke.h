#pragma once

#include "ui_graph.h"

#include <QApplication>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
#include <sstream>

namespace lab::ui {

inline bool testFailure(const char* stage) {
    std::cerr << "Ошибка проверки окна. " << stage << '\n';
    return false;
}

inline bool snapshot(QWidget& window, const QString& file, const QString& state = {}) {
    QApplication::processEvents();
    QFileInfo target(file);
    QString name = state.isEmpty() ? file : target.absolutePath() + "/" + target.completeBaseName()
                                         + "-" + state + ".png";
    QPixmap image = window.grab();
    return image.save(name) && QImage(name).size() == image.size();
}

// В тесте открывается обычный диалог Qt. Подтверждаем только путь в новом временном каталоге.
class CsvDialogTest : public QObject {
public:
    bool run(QAbstractButton* exportButton, const Timing& timing) {
        if (!folder_.isValid()) return false;
        file_ = folder_.filePath("замер.csv");
        QFile csv(file_);
        QTimer::singleShot(0, this, &CsvDialogTest::cancel);
        exportButton->click();
        if (!cancelled_ || csv.exists()) return testFailure("Отмена экспорта CSV");
        QTimer::singleShot(0, this, &CsvDialogTest::save);
        exportButton->click();
        if (!csv.open(QIODevice::ReadOnly | QIODevice::Text)) return testFailure("Временный CSV не создан");
        std::ostringstream expected;
        writeHeader(expected, timing.repeats);
        expected << '\n';
        writeTiming(expected, timing);
        expected << '\n';
        return csv.readAll().toStdString() == expected.str();
    }

private:
    QTemporaryDir folder_;
    QString file_;
    bool cancelled_ = false;

    QFileDialog* selectTemporaryFile() {
        QFileDialog* picker = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
        if (!picker) return nullptr;

        // На macOS активное поле имени сохраняет прежний текст при selectFile.
        if (picker->focusWidget()) picker->focusWidget()->clearFocus();
        picker->selectFile(file_);
        if (picker->selectedFiles().size() != 1 || picker->selectedFiles().first() != file_) {
            picker->reject();
            return nullptr;
        }
        return picker;
    }

    void cancel() {
        QFileDialog* picker = selectTemporaryFile();
        if (!picker) return;
        picker->reject();
        cancelled_ = true;
    }

    void save() {
        QFileDialog* picker = selectTemporaryFile();
        if (!picker) return;
        // Вызываем публичный слот QDialog, срабатывает проверка пути QFileDialog.
        QDialog* dialog = picker;
        dialog->accept();
    }
};

// QTimer вызывает эти функции во вложенном цикле событий открытого окна.
inline void createDenseGraph() {
    NewGraph* dialog = dynamic_cast<NewGraph*>(QApplication::activeModalWidget());
    if (!dialog) return;
    dialog->topology->setCurrentIndex(4);
    dialog->edges->setText("16");
    dialog->create->click();
    if (dialog->error->text().isEmpty()) {
        dialog->reject();
        return;
    }
    dialog->edges->setText("15");
    dialog->create->click();
}

inline void createLargeGraph() {
    NewGraph* dialog = dynamic_cast<NewGraph*>(QApplication::activeModalWidget());
    if (!dialog) return;
    dialog->topology->setCurrentIndex(3);
    dialog->vertices->setText("100");
    dialog->create->click();
}

inline void createEmptyGraph() {
    NewGraph* dialog = dynamic_cast<NewGraph*>(QApplication::activeModalWidget());
    if (!dialog) return;
    dialog->vertices->setText("0");
    dialog->create->click();
}

} // namespace lab::ui
