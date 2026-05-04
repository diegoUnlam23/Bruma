#include "mainwindow.h"
#include "databasemagnament.h"
#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    if (!DatabaseManager::connect()) {
        QMessageBox::critical(nullptr, "Error de conexión",
            "No se pudo conectar a la base de datos BRUMA.\n"
            "Verifique que PostgreSQL esté activo y la configuración sea correcta.");
        return 1;
    }

    MainWindow w;
    w.showMaximized();
    return a.exec();
}
