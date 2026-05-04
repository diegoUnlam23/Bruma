#include "wclientes.h"
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSqlError>

wClientes::wClientes(QWidget *parent) : QWidget(parent) {
    // 1. Configurar el Modelo (La conexión con PostgreSQL)
    modeloBD = new QSqlTableModel(this);
    modeloBD->setTable("clientes"); // El nombre exacto de tu tabla en Postgres

    // OnFieldChange guarda en la BD en el momento que terminas de editar una celda
    modeloBD->setEditStrategy(QSqlTableModel::OnFieldChange);
    modeloBD->select(); // Cargar los datos

    // Cambiar los títulos de las columnas para que se vean bien
    modeloBD->setHeaderData(1, Qt::Horizontal, "Nombre Completo");
    modeloBD->setHeaderData(2, Qt::Horizontal, "CUIT/RFC");
    modeloBD->setHeaderData(3, Qt::Horizontal, "Dirección");
    modeloBD->setHeaderData(4, Qt::Horizontal, "Email");

    // 2. Configurar la Vista (La tabla visual)
    tablaVista = new QTableView(this);
    tablaVista->setModel(modeloBD);
    tablaVista->hideColumn(0); // Ocultamos el 'id' para que el usuario no lo modifique

    // Hacer que la última columna se estire para ocupar el espacio vacío
    tablaVista->horizontalHeader()->setStretchLastSection(true);
    // Alternar colores de las filas para mejor lectura
    tablaVista->setAlternatingRowColors(true);

    // 3. Crear los Botones
    btnAgregar = new QPushButton("➕ Añadir Nuevo Cliente", this);
    btnEliminar = new QPushButton("❌ Eliminar Seleccionado", this);

    // Un poco de estilo para los botones
    btnAgregar->setStyleSheet("background-color: #27ae60; color: white; padding: 8px; border-radius: 4px;");
    btnEliminar->setStyleSheet("background-color: #e74c3c; color: white; padding: 8px; border-radius: 4px;");

    // 4. Ordenar todo en la pantalla (Layouts)
    QVBoxLayout *layoutPrincipal = new QVBoxLayout(this);
    QHBoxLayout *layoutBotones = new QHBoxLayout();

    layoutBotones->addWidget(btnAgregar);
    layoutBotones->addWidget(btnEliminar);
    layoutBotones->addStretch(); // Empuja los botones a la izquierda

    layoutPrincipal->addWidget(tablaVista);
    layoutPrincipal->addLayout(layoutBotones);

    // 5. Conectar los botones con sus funciones
    connect(btnAgregar, &QPushButton::clicked, this, &wClientes::agregarCliente);
    connect(btnEliminar, &QPushButton::clicked, this, &wClientes::eliminarCliente);
}

// Función para agregar una fila vacía y empezar a escribir
void wClientes::agregarCliente() {
    int filaNueva = modeloBD->rowCount();
    modeloBD->insertRow(filaNueva);

    // Seleccionamos automáticamente la nueva celda para que el usuario escriba de inmediato
    QModelIndex index = modeloBD->index(filaNueva, 1);
    tablaVista->setCurrentIndex(index);
    tablaVista->edit(index);
}

// Función para borrar el cliente seleccionado
void wClientes::eliminarCliente() {
    int filaSeleccionada = tablaVista->currentIndex().row();

    if (filaSeleccionada < 0) {
        QMessageBox::warning(this, "Aviso", "Por favor, selecciona un cliente para eliminar.");
        return;
    }

    QMessageBox::StandardButton confirmacion;
    confirmacion = QMessageBox::question(this, "Confirmar",
                                         "¿Estás seguro de que deseas eliminar este cliente?",
                                         QMessageBox::Yes | QMessageBox::No);

    if (confirmacion == QMessageBox::Yes) {
        modeloBD->removeRow(filaSeleccionada);
        modeloBD->select(); // Refrescar la tabla
    }
}