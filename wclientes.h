#ifndef WCLIENTES_H
#define WCLIENTES_H

#include <QWidget>
#include <QTableView>
#include <QSqlTableModel>
#include <QPushButton>

class wClientes : public QWidget {
    Q_OBJECT

public:
    explicit wClientes(QWidget *parent = nullptr);

private:
    QTableView *tablaVista;
    QSqlTableModel *modeloBD;
    QPushButton *btnAgregar;
    QPushButton *btnEliminar;

private slots:
    void agregarCliente();
    void eliminarCliente();
};

#endif // WCLIENTES_H
