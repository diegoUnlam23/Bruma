#ifndef DATABASEMAGNAMENT_H
#define DATABASEMAGNAMENT_H
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

class DatabaseManager {
public:
    static bool connect(){

        QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");

        db.setHostName("localhost");
        db.setPort(5432);
        db.setDatabaseName("bruma");
        db.setUserName("postgres");
        db.setPassword("admin");

        if( !db.open() ){
            qDebug() << "Error al conectarse a PostgreSQL : "<< db.lastError().text();
            return false;
        }

        qDebug() << "Conexion existosa";
        return true;
    }

};

#endif // DATABASEMAGNAMENT_H
