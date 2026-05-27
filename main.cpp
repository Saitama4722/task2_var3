#include <QApplication>
#include <QLocale>
#include "main_window.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // Используем стандартную "C" локаль для разбора чисел в полях ввода,
    // но русский язык для интерфейса
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));

    MainWindow window;
    window.show();

    return app.exec();
}
