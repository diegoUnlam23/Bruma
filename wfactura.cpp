#include "wfactura.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>
#include <QFont>
#include <QShortcut>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlDatabase>

wFactura::wFactura(QWidget *parent) : QWidget(parent) {

    // ── Encabezado de página ─────────────────────────────────────────────────
    auto *pageHeader = new QWidget(this);
    pageHeader->setFixedHeight(66);
    pageHeader->setStyleSheet("background:#1a3d28;");

    auto *lblTitulo = new QLabel("  Nueva Venta  —  POS", pageHeader);
    QFont fT; fT.setPointSize(18); fT.setBold(true);
    lblTitulo->setFont(fT);
    lblTitulo->setStyleSheet("color:#ecf0f1; background:transparent;");

    auto *lblSub = new QLabel("  Escaneá un código de barra para agregar productos", pageHeader);
    lblSub->setStyleSheet("color:#52b788; font-size:10pt; background:transparent;");

    auto *hdrLay = new QVBoxLayout(pageHeader);
    hdrLay->setContentsMargins(16, 8, 16, 6);
    hdrLay->setSpacing(2);
    hdrLay->addWidget(lblTitulo);
    hdrLay->addWidget(lblSub);

    // ── Barra de escaneo ─────────────────────────────────────────────────────
    m_edtBarra = new QLineEdit(this);
    m_edtBarra->setPlaceholderText("Escanear o ingresar código de barra...");
    QFont fScan; fScan.setPointSize(14);
    m_edtBarra->setFont(fScan);
    m_edtBarra->setMinimumHeight(44);
    m_edtBarra->setStyleSheet(
        "QLineEdit {"
        "  border:2px solid #bdc3c7;"
        "  border-radius:6px;"
        "  padding:4px 14px;"
        "  background:white;"
        "}"
        "QLineEdit:focus { border-color:#1abc9c; }");

    m_spnCant = new QSpinBox(this);
    m_spnCant->setRange(1, 9999);
    m_spnCant->setValue(1);
    m_spnCant->setFont(fScan);
    m_spnCant->setMinimumHeight(44);
    m_spnCant->setPrefix("+ ");
    m_spnCant->setFixedWidth(100);
    m_spnCant->setToolTip("Cantidad a agregar. Si el artículo ya está en la lista, se acumula.");

    auto *btnBuscar = new QPushButton("Agregar", this);
    btnBuscar->setFont(fScan);
    btnBuscar->setMinimumHeight(44);
    btnBuscar->setStyleSheet(
        "QPushButton { background:#2980b9; color:white; padding:0 20px; border-radius:6px; }"
        "QPushButton:hover { background:#3498db; }"
        "QPushButton:pressed { background:#1c6ea4; }");

    auto *layScan = new QHBoxLayout;
    layScan->setSpacing(8);
    layScan->addWidget(new QLabel("Código:"));
    layScan->addWidget(m_edtBarra, 3);
    layScan->addWidget(m_spnCant);
    layScan->addWidget(btnBuscar);

    // ── Tabla de ítems (fuente 16pt) ─────────────────────────────────────────
    m_tablaItems = new QTableWidget(0, 6, this);
    m_tablaItems->setHorizontalHeaderLabels({"ID", "Descripción", "Cant", "P.Neto", "IVA%", "Subtotal"});
    m_tablaItems->hideColumn(COL_ARTID);
    m_tablaItems->horizontalHeader()->setSectionResizeMode(COL_DESC,  QHeaderView::Stretch);
    m_tablaItems->horizontalHeader()->setSectionResizeMode(COL_CANT,  QHeaderView::Fixed);
    m_tablaItems->horizontalHeader()->setSectionResizeMode(COL_PNETO, QHeaderView::ResizeToContents);
    m_tablaItems->horizontalHeader()->setSectionResizeMode(COL_IMP,   QHeaderView::ResizeToContents);
    m_tablaItems->horizontalHeader()->setSectionResizeMode(COL_STOT,  QHeaderView::ResizeToContents);
    m_tablaItems->setColumnWidth(COL_CANT, 80);
    m_tablaItems->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tablaItems->setAlternatingRowColors(true);
    m_tablaItems->verticalHeader()->setVisible(false);
    m_tablaItems->setShowGrid(false);

    QFont fTable; fTable.setPointSize(16);
    m_tablaItems->setFont(fTable);
    m_tablaItems->horizontalHeader()->setMinimumHeight(46);
    m_tablaItems->verticalHeader()->setDefaultSectionSize(50);

    m_tablaItems->horizontalHeader()->setStyleSheet(
        "QHeaderView::section {"
        "  background-color: #1a3d28;"
        "  color: #ecf0f1;"
        "  padding: 0 14px;"
        "  font-size: 13pt;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-right: 1px solid #154d22;"
        "}"
        "QHeaderView::section:last { border-right: none; }"
        "QHeaderView::section:hover { background-color: #1f5233; }");

    m_tablaItems->setStyleSheet(
        "QTableWidget {"
        "  background: white;"
        "  alternate-background-color: #f0faf4;"
        "  border: none;"
        "  selection-background-color: #27ae60;"
        "  selection-color: white;"
        "}"
        "QTableWidget::item { padding: 4px 10px; border-bottom: 1px solid #e8f5ee; }"
        "QTableWidget::item:hover { background: #e2f5eb; }"
        "QTableWidget::item:selected { background: #27ae60; color: white; }");

    auto *btnEliminarItem = new QPushButton("Eliminar ítem", this);
    btnEliminarItem->setStyleSheet(
        "QPushButton { background:#e74c3c; color:white; padding:6px 16px; border-radius:5px; }"
        "QPushButton:hover { background:#c0392b; }");
    auto *btnLimpiar = new QPushButton("Limpiar venta", this);
    btnLimpiar->setStyleSheet(
        "QPushButton { background:#7f8c8d; color:white; padding:6px 16px; border-radius:5px; }"
        "QPushButton:hover { background:#636e72; }");

    auto *layAcciones = new QHBoxLayout;
    layAcciones->addWidget(btnEliminarItem);
    layAcciones->addWidget(btnLimpiar);
    layAcciones->addStretch();

    // ── Combos de cabecera ───────────────────────────────────────────────────
    m_cmbCliente = new QComboBox(this);
    m_cmbPago    = new QComboBox(this);
    m_cmbCaja    = new QComboBox(this);
    m_cmbCliente->setMinimumWidth(220);
    const QString cmbStyle =
        "QComboBox { border:1px solid #bdc3c7; border-radius:4px;"
        "  padding:4px 8px; background:white; font-size:12pt; }"
        "QComboBox:focus { border-color:#27ae60; }";
    m_cmbCliente->setStyleSheet(cmbStyle);
    m_cmbPago->setStyleSheet(cmbStyle);
    m_cmbCaja->setStyleSheet(cmbStyle);

    auto *layCombos = new QHBoxLayout;
    layCombos->setSpacing(14);
    layCombos->addWidget(new QLabel("Cliente:"));
    layCombos->addWidget(m_cmbCliente);
    layCombos->addWidget(new QLabel("Tipo de pago:"));
    layCombos->addWidget(m_cmbPago);
    layCombos->addWidget(new QLabel("Caja:"));
    layCombos->addWidget(m_cmbCaja);
    layCombos->addStretch();

    // ── Total (máxima visibilidad) ───────────────────────────────────────────
    m_lblTotal = new QLabel("$ 0,00", this);
    QFont fTotal; fTotal.setPointSize(40); fTotal.setBold(true);
    m_lblTotal->setFont(fTotal);
    m_lblTotal->setAlignment(Qt::AlignCenter);
    m_lblTotal->setMinimumHeight(112);
    m_lblTotal->setStyleSheet(
        "background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "  stop:0 #1a5c2a, stop:0.5 #1e6b31, stop:1 #1a5c2a);"
        "color: #ffffff;"
        "padding: 16px;"
        "border-radius: 10px;"
        "border: 2px solid #27ae60;"
        "letter-spacing: 2px;");

    // ── Botones de acción ────────────────────────────────────────────────────
    m_btnConfirmar = new QPushButton("✔  CONFIRMAR VENTA    [F5]", this);
    QFont fBtn; fBtn.setPointSize(13); fBtn.setBold(true);
    m_btnConfirmar->setFont(fBtn);
    m_btnConfirmar->setMinimumHeight(46);
    m_btnConfirmar->setStyleSheet(
        "QPushButton { background:#27ae60; color:white; border-radius:7px; }"
        "QPushButton:hover { background:#2ecc71; }"
        "QPushButton:pressed { background:#1e8449; }");

    m_btnCancelar = new QPushButton("✕  Cancelar    [F6]", this);
    m_btnCancelar->setFont(fBtn);
    m_btnCancelar->setMinimumHeight(46);
    m_btnCancelar->setStyleSheet(
        "QPushButton { background:#c0392b; color:white; border-radius:7px; }"
        "QPushButton:hover { background:#e74c3c; }"
        "QPushButton:pressed { background:#922b21; }");

    auto *layBtns = new QHBoxLayout;
    layBtns->setSpacing(10);
    layBtns->addWidget(m_btnConfirmar, 3);
    layBtns->addWidget(m_btnCancelar, 1);

    // ── Body con padding ─────────────────────────────────────────────────────
    auto *body = new QWidget(this);
    body->setStyleSheet("background:#f5f7fa;");
    auto *bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(12, 10, 12, 10);
    bodyLay->setSpacing(8);
    bodyLay->addLayout(layScan);
    bodyLay->addWidget(m_tablaItems, 1);
    bodyLay->addLayout(layAcciones);
    bodyLay->addLayout(layCombos);
    bodyLay->addWidget(m_lblTotal);
    bodyLay->addLayout(layBtns);

    // ── Layout raíz ──────────────────────────────────────────────────────────
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    lay->addWidget(pageHeader);
    lay->addWidget(body, 1);

    // ── Conexiones ──────────────────────────────────────────────────────────
    connect(m_edtBarra,      &QLineEdit::returnPressed, this, &wFactura::buscarBarra);
    connect(btnBuscar,       &QPushButton::clicked,     this, &wFactura::buscarBarra);
    connect(btnEliminarItem, &QPushButton::clicked,     this, &wFactura::eliminarItem);
    connect(btnLimpiar,      &QPushButton::clicked,     this, &wFactura::limpiarVenta);
    connect(m_btnConfirmar,  &QPushButton::clicked,     this, [this]{ confirmarVenta(); });
    connect(m_btnCancelar,   &QPushButton::clicked,     this, &wFactura::limpiarVenta);

    new QShortcut(QKeySequence(Qt::Key_F5), this, [this]{ confirmarVenta(); });
    new QShortcut(QKeySequence(Qt::Key_F6), this, [this]{ limpiarVenta(); });

    connect(m_tablaItems, &QTableWidget::itemChanged,
            this, [this](QTableWidgetItem *item) {
        if (item && item->column() == COL_CANT)
            recalcularTotal();
    });

    cargarCombos();
    m_edtBarra->setFocus();
}

void wFactura::cargarCombos() {
    m_cmbCliente->clear();
    m_cmbCliente->addItem("-- Sin cliente --", QVariant());
    QSqlQuery q("SELECT ent_id, ent_desc FROM general.entidad "
                "WHERE ent_tip = 'Cliente' ORDER BY ent_desc");
    while (q.next())
        m_cmbCliente->addItem(q.value(1).toString(), q.value(0).toInt());

    m_cmbPago->clear();
    q.exec("SELECT tpa_cod, tpa_desc FROM general.tpago ORDER BY tpa_desc");
    while (q.next())
        m_cmbPago->addItem(q.value(1).toString(), q.value(0).toInt());

    m_cmbCaja->clear();
    m_cmbCaja->addItem("-- Sin caja --", QVariant());
    q.exec("SELECT caja_cod FROM general.caja WHERE caja_estado = 'Abierta' ORDER BY caja_cod");
    while (q.next())
        m_cmbCaja->addItem(QString("Caja #%1").arg(q.value(0).toInt()), q.value(0).toInt());
}

void wFactura::buscarBarra() {
    const QString barra = m_edtBarra->text().trimmed();
    if (barra.isEmpty()) return;

    QSqlQuery q;
    q.prepare(
        "SELECT a.art_id, a.art_desc, a.art_pneto, COALESCE(i.imp_porc, 0) "
        "FROM inventario.barra b "
        "JOIN inventario.articulo a ON a.art_id = b.articulo "
        "LEFT JOIN general.impuesto i ON i.imp_cod = a.art_imp "
        "WHERE b.cod_barra = :barra");
    q.bindValue(":barra", barra);

    if (!q.exec() || !q.next()) {
        QMessageBox::warning(this, "No encontrado",
            QString("El código '%1' no existe en el sistema.").arg(barra));
        m_edtBarra->selectAll();
        m_edtBarra->setFocus();
        return;
    }

    const QString artId = q.value(0).toString();
    const int cantAgregar = m_spnCant->value();

    for (int row = 0; row < m_tablaItems->rowCount(); row++) {
        if (m_tablaItems->item(row, COL_ARTID)->text() == artId) {
            m_actualizando = true;
            int nueva = m_tablaItems->item(row, COL_CANT)->text().toInt() + cantAgregar;
            m_tablaItems->item(row, COL_CANT)->setText(QString::number(nueva));
            m_actualizando = false;
            recalcularTotal();
            m_edtBarra->clear();
            m_spnCant->setValue(1);
            m_edtBarra->setFocus();
            return;
        }
    }

    ItemVenta it;
    it.artId      = artId;
    it.desc       = q.value(1).toString();
    it.precioNeto = q.value(2).toDouble();
    it.impPorc    = q.value(3).toDouble();
    it.cantidad   = cantAgregar;
    agregarItem(it);

    m_edtBarra->clear();
    m_spnCant->setValue(1);
    m_edtBarra->setFocus();
}

void wFactura::agregarItem(const ItemVenta &item) {
    m_actualizando = true;

    const int row = m_tablaItems->rowCount();
    m_tablaItems->insertRow(row);

    auto mk = [](const QString &text, bool editable = false) {
        auto *it = new QTableWidgetItem(text);
        if (!editable)
            it->setFlags(it->flags() & ~Qt::ItemIsEditable);
        return it;
    };

    m_tablaItems->setItem(row, COL_ARTID, mk(item.artId));
    m_tablaItems->setItem(row, COL_DESC,  mk(item.desc));
    m_tablaItems->setItem(row, COL_CANT,  mk(QString::number(item.cantidad), true));
    m_tablaItems->setItem(row, COL_PNETO, mk(QString::number(item.precioNeto, 'f', 2)));
    m_tablaItems->setItem(row, COL_IMP,   mk(QString::number(item.impPorc,    'f', 2) + "%"));
    m_tablaItems->setItem(row, COL_STOT,  mk(QString::number(item.subtotal(), 'f', 2)));

    m_tablaItems->item(row, COL_PNETO)->setData(Qt::UserRole, item.precioNeto);
    m_tablaItems->item(row, COL_IMP)->setData(Qt::UserRole,   item.impPorc);

    m_actualizando = false;
    recalcularTotal();
}

void wFactura::eliminarItem() {
    const int row = m_tablaItems->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Aviso", "Seleccioná un ítem para eliminar.");
        return;
    }
    m_tablaItems->removeRow(row);
    recalcularTotal();
}

void wFactura::limpiarVenta() {
    m_tablaItems->setRowCount(0);
    m_lblTotal->setText("$ 0,00");
    m_edtBarra->setFocus();
}

void wFactura::recalcularTotal() {
    if (m_actualizando) return;
    m_actualizando = true;

    double total = 0.0;
    for (int row = 0; row < m_tablaItems->rowCount(); row++) {
        const int    cant  = qMax(1, m_tablaItems->item(row, COL_CANT)->text().toInt());
        const double pneto = m_tablaItems->item(row, COL_PNETO)->data(Qt::UserRole).toDouble();
        const double porc  = m_tablaItems->item(row, COL_IMP)->data(Qt::UserRole).toDouble();
        const double stot  = cant * (pneto + pneto * porc / 100.0);

        m_tablaItems->item(row, COL_STOT)->setText(QString::number(stot, 'f', 2));
        total += stot;
    }

    m_lblTotal->setText(QString("$ %1").arg(total, 0, 'f', 2));
    m_actualizando = false;
}

bool wFactura::confirmarVenta() {
    if (m_tablaItems->rowCount() == 0) {
        QMessageBox::warning(this, "Venta vacía", "Agregá al menos un producto antes de confirmar.");
        return false;
    }
    const QVariant tpagData = m_cmbPago->currentData();
    if (!tpagData.isValid() || tpagData.isNull()) {
        QMessageBox::warning(this, "Tipo de pago", "Seleccioná un tipo de pago.");
        return false;
    }

    double total = 0.0;
    for (int row = 0; row < m_tablaItems->rowCount(); row++) {
        const int    cant  = qMax(1, m_tablaItems->item(row, COL_CANT)->text().toInt());
        const double pneto = m_tablaItems->item(row, COL_PNETO)->data(Qt::UserRole).toDouble();
        const double porc  = m_tablaItems->item(row, COL_IMP)->data(Qt::UserRole).toDouble();
        total += cant * (pneto + pneto * porc / 100.0);
    }

    QSqlDatabase db = QSqlDatabase::database();
    if (!db.transaction()) {
        QMessageBox::critical(this, "Error de transacción",
            "No se pudo iniciar la transacción:\n" + db.lastError().text());
        return false;
    }

    QSqlQuery q;
    q.prepare("INSERT INTO venta.factu (fac_cli, fac_tpag, fac_caj, fac_tot) "
              "VALUES (:cli, :tpag, :caj, :tot) RETURNING fac_cod");

    auto toNullable = [](const QVariant &v) -> QVariant {
        return (v.isValid() && !v.isNull()) ? v : QVariant(QMetaType::fromType<int>());
    };

    q.bindValue(":cli",  toNullable(m_cmbCliente->currentData()));
    q.bindValue(":tpag", tpagData.toInt());
    q.bindValue(":caj",  toNullable(m_cmbCaja->currentData()));
    q.bindValue(":tot",  total);

    if (!q.exec() || !q.next()) {
        db.rollback();
        QMessageBox::critical(this, "Error al guardar factura", q.lastError().text());
        return false;
    }
    const int facCod = q.value(0).toInt();

    for (int row = 0; row < m_tablaItems->rowCount(); row++) {
        const QString artId = m_tablaItems->item(row, COL_ARTID)->text();
        const QString desc  = m_tablaItems->item(row, COL_DESC)->text();
        const int     cant  = qMax(1, m_tablaItems->item(row, COL_CANT)->text().toInt());
        const double  pneto = m_tablaItems->item(row, COL_PNETO)->data(Qt::UserRole).toDouble();
        const double  porc  = m_tablaItems->item(row, COL_IMP)->data(Qt::UserRole).toDouble();
        const double  stot  = cant * (pneto + pneto * porc / 100.0);

        q.prepare("INSERT INTO venta.dfactu "
                  "(dfac_cod,dfac_item,dfac_art,dfac_desc,dfac_puni,dfac_can,dfac_stot) "
                  "VALUES (:cod,:item,:art,:desc,:puni,:can,:stot)");
        q.bindValue(":cod",  facCod);
        q.bindValue(":item", row + 1);
        q.bindValue(":art",  artId);
        q.bindValue(":desc", desc);
        q.bindValue(":puni", pneto);
        q.bindValue(":can",  cant);
        q.bindValue(":stot", stot);

        if (!q.exec()) {
            db.rollback();
            QMessageBox::critical(this, "Error en detalle",
                QString("Error al guardar ítem %1:\n%2").arg(row+1).arg(q.lastError().text()));
            return false;
        }
    }

    db.commit();
    QMessageBox::information(this, "Venta registrada",
        QString("Factura #%1 guardada.\nTotal: $ %2").arg(facCod).arg(total, 0, 'f', 2));
    limpiarVenta();
    cargarCombos();
    return true;
}
