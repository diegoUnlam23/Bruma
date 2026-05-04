#ifndef WFACTURA_H
#define WFACTURA_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>

struct ItemVenta {
    QString artId;
    QString desc;
    int     cantidad   = 1;
    double  precioNeto = 0.0;
    double  impPorc    = 0.0;

    double subtotal() const {
        return cantidad * (precioNeto + precioNeto * impPorc / 100.0);
    }
};

// POS Facturador: escaneo de barras, cálculo en tiempo real y registro atómico
class wFactura : public QWidget {
    Q_OBJECT
public:
    explicit wFactura(QWidget *parent = nullptr);

private:
    static constexpr int COL_ARTID = 0;
    static constexpr int COL_DESC  = 1;
    static constexpr int COL_CANT  = 2;
    static constexpr int COL_PNETO = 3;
    static constexpr int COL_IMP   = 4;
    static constexpr int COL_STOT  = 5;

    QLineEdit    *m_edtBarra;
    QSpinBox     *m_spnCant;
    QTableWidget *m_tablaItems;
    QLabel       *m_lblTotal;
    QComboBox    *m_cmbCliente;
    QComboBox    *m_cmbPago;
    QComboBox    *m_cmbCaja;
    QPushButton  *m_btnConfirmar;
    QPushButton  *m_btnCancelar;

    bool m_actualizando = false;

    void cargarCombos();
    void buscarBarra();
    void agregarItem(const ItemVenta &item);
    void eliminarItem();
    void limpiarVenta();
    void recalcularTotal();
    bool confirmarVenta();
};

#endif // WFACTURA_H
