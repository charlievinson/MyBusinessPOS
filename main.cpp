#include <QApplication>
#include "mainwindow.h"
#include "databasemanager.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    DatabaseManager db;

    MainWindow w(&db);
    w.show();  // Show the main window directly; the login keypad is inside it

    return a.exec();
}

