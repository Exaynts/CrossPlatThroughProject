#include "mainwindow.h"
#include <QApplication>
#include "logger.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("QtNutritionDiary");
    app.setApplicationVersion("1.0");

    Logger::init();

    MainWindow w;
    w.show();

    const int result = app.exec();

    Logger::close();
    return result;
}
