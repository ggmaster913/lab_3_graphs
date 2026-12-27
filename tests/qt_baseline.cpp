// Контрольный процесс для проверки утечек в том же окружении Qt без библиотеки графов.
#include <QApplication>
#include <QLineEdit>
#include <QStyle>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setPalette(app.style()->standardPalette());
    QLineEdit input("0");
    input.show();
    app.processEvents();
}
