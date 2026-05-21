#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include "mainwindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("WinderCalculation");
    app.setApplicationDisplayName("Расчёт моталки");
    app.setOrganizationName("MMK");

    // Используем точку как разделитель десятичных для SpinBox
    QLocale locale(QLocale::Russian, QLocale::Russia);
    QLocale::setDefault(locale);

    MainWindow w;
    w.show();
    return app.exec();
}
