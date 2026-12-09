#include <QApplication>
#include <QMessageBox>
#include "database.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QString error;
    if (!Database::init(&error)) {
        QMessageBox::critical(nullptr, "Ошибка базы данных", error);
        return 1;
    }

    MainWindow w;
    w.show();
    return a.exec();
}
