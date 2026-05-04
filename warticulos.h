#ifndef WARTICULOS_H
#define WARTICULOS_H

#include <QWidget>
#include <QDialog>
#include <QTableView>
#include <QListWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QSqlRelationalTableModel>

// Gestión de múltiples códigos de barra para un artículo
class DialogBarra : public QDialog {
    Q_OBJECT
public:
    explicit DialogBarra(const QString &artId, QWidget *parent = nullptr);
private:
    QString     m_artId;
    QListWidget *m_lista;
    QLineEdit   *m_edtCodigo;

    void cargar();
    void agregar();
    void eliminar();
};

// Formulario de alta y edición de artículo
class DialogArticulo : public QDialog {
    Q_OBJECT
public:
    explicit DialogArticulo(QWidget *parent = nullptr);
    void cargarParaEdicion(const QString &artId);
    bool guardar();
private:
    bool    m_esEdicion     = false;
    QString m_artIdOriginal;

    QLineEdit      *m_edtId;
    QLineEdit      *m_edtDesc;
    QLineEdit      *m_edtUmed;
    QComboBox      *m_cmbCategoria;
    QComboBox      *m_cmbImpuesto;
    QDoubleSpinBox *m_spnPrecio;
    QDoubleSpinBox *m_spnPneto;
    QSpinBox       *m_spnCantMin;
    QSpinBox       *m_spnStock;

    void cargarCombos();
};

// Widget principal CRUD de artículos (inventario.articulo)
class wArticulos : public QWidget {
    Q_OBJECT
public:
    explicit wArticulos(QWidget *parent = nullptr);
private:
    QTableView                *m_tabla;
    QSqlRelationalTableModel  *m_modelo;
    QLineEdit                 *m_edtBuscar;
    QPushButton *m_btnNuevo, *m_btnEditar, *m_btnEliminar, *m_btnBarras;

    void configurarModelo();
    void refrescar();
    void nuevoArticulo();
    void editarArticulo();
    void eliminarArticulo();
    void gestionarBarras();
    void buscar(const QString &texto);
};

#endif // WARTICULOS_H
