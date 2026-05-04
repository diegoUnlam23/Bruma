#include "warticulos.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>
#include <QFrame>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRelationalDelegate>

// ─── DialogBarra ─────────────────────────────────────────────────────────────

DialogBarra::DialogBarra(const QString &artId, QWidget *parent)
    : QDialog(parent), m_artId(artId)
{
    setWindowTitle("Códigos de Barra — " + artId);
    setMinimumWidth(380);
    setWindowModality(Qt::ApplicationModal);

    m_lista     = new QListWidget(this);
    m_edtCodigo = new QLineEdit(this);
    m_edtCodigo->setPlaceholderText("Escanear o escribir código...");
    m_edtCodigo->setMinimumHeight(36);

    auto *btnAgregar  = new QPushButton("Agregar",               this);
    auto *btnEliminar = new QPushButton("Eliminar seleccionado", this);
    auto *btnCerrar   = new QPushButton("Cerrar",                this);

    btnAgregar->setStyleSheet("background:#27ae60;color:white;padding:6px 14px;");
    btnEliminar->setStyleSheet("background:#e74c3c;color:white;padding:6px 14px;");

    auto *filaCodigo = new QHBoxLayout;
    filaCodigo->addWidget(m_edtCodigo);
    filaCodigo->addWidget(btnAgregar);

    auto *lay = new QVBoxLayout(this);
    lay->addWidget(new QLabel("Códigos de barra asignados:"));
    lay->addWidget(m_lista);
    lay->addLayout(filaCodigo);
    lay->addWidget(btnEliminar);
    lay->addWidget(btnCerrar);

    connect(btnAgregar,  &QPushButton::clicked,     this, &DialogBarra::agregar);
    connect(m_edtCodigo, &QLineEdit::returnPressed, this, &DialogBarra::agregar);
    connect(btnEliminar, &QPushButton::clicked,     this, &DialogBarra::eliminar);
    connect(btnCerrar,   &QPushButton::clicked,     this, &QDialog::accept);

    cargar();
    m_edtCodigo->setFocus();
}

void DialogBarra::cargar() {
    m_lista->clear();
    QSqlQuery q;
    q.prepare("SELECT cod_barra FROM inventario.barra "
              "WHERE articulo = :id ORDER BY cod_barra");
    q.bindValue(":id", m_artId);
    if (q.exec())
        while (q.next())
            m_lista->addItem(q.value(0).toString());
}

void DialogBarra::agregar() {
    QString cod = m_edtCodigo->text().trimmed();
    if (cod.isEmpty()) return;

    QSqlQuery q;
    q.prepare("INSERT INTO inventario.barra (cod_barra, articulo) VALUES (:cod, :art)");
    q.bindValue(":cod", cod);
    q.bindValue(":art", m_artId);
    if (!q.exec()) {
        QMessageBox::critical(this, "Error", "No se pudo guardar el código:\n" + q.lastError().text());
        return;
    }
    m_edtCodigo->clear();
    cargar();
}

void DialogBarra::eliminar() {
    auto *item = m_lista->currentItem();
    if (!item) {
        QMessageBox::information(this, "Aviso", "Seleccioná un código para eliminar.");
        return;
    }
    if (QMessageBox::question(this, "Confirmar",
            QString("¿Eliminar código '%1'?").arg(item->text()),
            QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;

    QSqlQuery q;
    q.prepare("DELETE FROM inventario.barra WHERE cod_barra = :cod AND articulo = :art");
    q.bindValue(":cod", item->text());
    q.bindValue(":art", m_artId);
    if (!q.exec())
        QMessageBox::critical(this, "Error", q.lastError().text());
    else
        cargar();
}

// ─── DialogArticulo ───────────────────────────────────────────────────────────

DialogArticulo::DialogArticulo(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Artículo");
    setMinimumWidth(460);
    setWindowModality(Qt::ApplicationModal);

    // ── Estilos generales del dialog ─────────────────────────────────────────
    setStyleSheet(
        "QDialog { background: #f4f6f8; }"
        "QLabel  { color: #2c3e50; font-size: 11pt; font-weight: 600; }"
        "QLineEdit, QComboBox, QDoubleSpinBox, QSpinBox {"
        "  border: 1px solid #ced4da;"
        "  border-radius: 5px;"
        "  padding: 5px 10px;"
        "  font-size: 11pt;"
        "  background: #ffffff;"
        "  min-height: 30px;"
        "}"
        "QLineEdit:focus, QComboBox:focus,"
        "QDoubleSpinBox:focus, QSpinBox:focus {"
        "  border: 2px solid #3498db;"
        "  background: #fafeff;"
        "}"
        "QLineEdit:disabled {"
        "  background: #e9ecef;"
        "  color: #6c757d;"
        "}"
        "QComboBox::drop-down { border: none; width: 24px; }"
        "QComboBox::down-arrow { width: 12px; height: 12px; }");

    m_edtId   = new QLineEdit(this);  m_edtId->setMaxLength(50);
    m_edtDesc = new QLineEdit(this);  m_edtDesc->setMaxLength(150);
    m_edtUmed = new QLineEdit(this);  m_edtUmed->setMaxLength(20);
    m_edtUmed->setPlaceholderText("UN / KG / LT...");
    m_edtId->setPlaceholderText("Ej: ART-001");

    m_cmbCategoria = new QComboBox(this);
    m_cmbImpuesto  = new QComboBox(this);

    m_spnPrecio = new QDoubleSpinBox(this);
    m_spnPrecio->setRange(0, 9999999.99);
    m_spnPrecio->setDecimals(2);
    m_spnPrecio->setPrefix("$ ");

    m_spnPneto = new QDoubleSpinBox(this);
    m_spnPneto->setRange(0, 9999999.99);
    m_spnPneto->setDecimals(2);
    m_spnPneto->setPrefix("$ ");

    m_spnCantMin = new QSpinBox(this);  m_spnCantMin->setRange(0, 9999);
    m_spnStock   = new QSpinBox(this);  m_spnStock->setRange(0, 999999);

    // ── Formulario ───────────────────────────────────────────────────────────
    auto *form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    form->addRow("Código *:",         m_edtId);
    form->addRow("Descripción *:",    m_edtDesc);
    form->addRow("Unidad de medida:", m_edtUmed);
    form->addRow("Categoría *:",      m_cmbCategoria);
    form->addRow("Impuesto:",         m_cmbImpuesto);
    form->addRow("Precio venta:",     m_spnPrecio);
    form->addRow("Precio neto:",      m_spnPneto);
    form->addRow("Cantidad mínima:",  m_spnCantMin);
    form->addRow("Stock actual:",     m_spnStock);

    // ── Separador ────────────────────────────────────────────────────────────
    auto *sep = new QFrame(this);
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("background:#dee2e6; max-height:1px; border:none;");

    // ── Botones ──────────────────────────────────────────────────────────────
    auto *btns = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(btns, &QDialogButtonBox::accepted, this, [this]{ if (guardar()) accept(); });
    connect(btns, &QDialogButtonBox::rejected, this, &QDialog::reject);

    if (auto *ok = btns->button(QDialogButtonBox::Ok)) {
        ok->setText("Guardar");
        ok->setMinimumHeight(38);
        ok->setMinimumWidth(100);
        ok->setStyleSheet(
            "QPushButton { background:#27ae60; color:white; border-radius:5px;"
            "  font-size:11pt; padding:0 20px; border:none; }"
            "QPushButton:hover   { background:#2ecc71; }"
            "QPushButton:pressed { background:#1e8449; }");
    }
    if (auto *cancel = btns->button(QDialogButtonBox::Cancel)) {
        cancel->setText("Cancelar");
        cancel->setMinimumHeight(38);
        cancel->setMinimumWidth(100);
        cancel->setStyleSheet(
            "QPushButton { background:#95a5a6; color:white; border-radius:5px;"
            "  font-size:11pt; padding:0 20px; border:none; }"
            "QPushButton:hover   { background:#7f8c8d; }"
            "QPushButton:pressed { background:#636e72; }");
    }

    // ── Layout ───────────────────────────────────────────────────────────────
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(20, 18, 20, 16);
    lay->setSpacing(12);
    lay->addLayout(form);
    lay->addWidget(sep);
    lay->addWidget(btns);

    cargarCombos();
}

void DialogArticulo::cargarCombos() {
    m_cmbCategoria->clear();
    QSqlQuery q("SELECT cat_cod, cat_desc FROM inventario.categoria ORDER BY cat_desc");
    while (q.next())
        m_cmbCategoria->addItem(q.value(1).toString(), q.value(0).toInt());

    m_cmbImpuesto->clear();
    m_cmbImpuesto->addItem("Sin impuesto", QVariant());
    q.exec("SELECT imp_cod, imp_desc, imp_porc FROM general.impuesto ORDER BY imp_porc");
    while (q.next())
        m_cmbImpuesto->addItem(
            QString("%1 (%2%)").arg(q.value(1).toString()).arg(q.value(2).toDouble()),
            q.value(0).toInt());
}

void DialogArticulo::cargarParaEdicion(const QString &artId) {
    m_esEdicion     = true;
    m_artIdOriginal = artId;
    setWindowTitle("Editar Artículo — " + artId);

    QSqlQuery q;
    q.prepare("SELECT art_id, art_desc, art_umed, art_cat, art_imp, "
              "art_pre, art_pneto, art_cmin, art_cant "
              "FROM inventario.articulo WHERE art_id = :id");
    q.bindValue(":id", artId);
    if (!q.exec() || !q.next()) return;

    m_edtId->setText(q.value(0).toString());
    m_edtId->setEnabled(false);
    m_edtDesc->setText(q.value(1).toString());
    m_edtUmed->setText(q.value(2).toString());

    int idxCat = m_cmbCategoria->findData(q.value(3).toInt());
    if (idxCat >= 0) m_cmbCategoria->setCurrentIndex(idxCat);

    if (!q.value(4).isNull()) {
        int idxImp = m_cmbImpuesto->findData(q.value(4).toInt());
        if (idxImp >= 0) m_cmbImpuesto->setCurrentIndex(idxImp);
    }
    m_spnPrecio->setValue(q.value(5).toDouble());
    m_spnPneto->setValue(q.value(6).toDouble());
    m_spnCantMin->setValue(q.value(7).toInt());
    m_spnStock->setValue(q.value(8).toInt());
}

bool DialogArticulo::guardar() {
    const QString id   = m_edtId->text().trimmed();
    const QString desc = m_edtDesc->text().trimmed();
    if (id.isEmpty() || desc.isEmpty()) {
        QMessageBox::warning(this, "Validación", "Código y descripción son obligatorios.");
        return false;
    }
    if (m_cmbCategoria->count() == 0) {
        QMessageBox::warning(this, "Validación", "No hay categorías. Creá una primero.");
        return false;
    }

    QVariant impCod = m_cmbImpuesto->currentData();

    QSqlQuery q;
    if (m_esEdicion) {
        q.prepare("UPDATE inventario.articulo SET "
                  "art_desc=:desc, art_umed=:umed, art_cat=:cat, art_imp=:imp, "
                  "art_pre=:pre, art_pneto=:pneto, art_cmin=:cmin, art_cant=:cant "
                  "WHERE art_id=:id");
    } else {
        q.prepare("INSERT INTO inventario.articulo "
                  "(art_id,art_desc,art_umed,art_cat,art_imp,art_pre,art_pneto,art_cmin,art_cant) "
                  "VALUES (:id,:desc,:umed,:cat,:imp,:pre,:pneto,:cmin,:cant)");
    }
    q.bindValue(":id",    id);
    q.bindValue(":desc",  desc);
    q.bindValue(":umed",  m_edtUmed->text().trimmed());
    q.bindValue(":cat",   m_cmbCategoria->currentData().toInt());
    q.bindValue(":imp",   (impCod.isValid() && !impCod.isNull())
                              ? impCod : QVariant(QMetaType::fromType<int>()));
    q.bindValue(":pre",   m_spnPrecio->value());
    q.bindValue(":pneto", m_spnPneto->value());
    q.bindValue(":cmin",  m_spnCantMin->value());
    q.bindValue(":cant",  m_spnStock->value());

    if (!q.exec()) {
        QMessageBox::critical(this, "Error al guardar", q.lastError().text());
        return false;
    }
    return true;
}

// ─── wArticulos ──────────────────────────────────────────────────────────────

wArticulos::wArticulos(QWidget *parent) : QWidget(parent) {

    // ── Encabezado de página ─────────────────────────────────────────────────
    auto *pageHeader = new QWidget(this);
    pageHeader->setFixedHeight(66);
    pageHeader->setStyleSheet("background:#2c3e50;");

    auto *lblTitulo = new QLabel("  Gestión de Productos", pageHeader);
    QFont fT; fT.setPointSize(18); fT.setBold(true);
    lblTitulo->setFont(fT);
    lblTitulo->setStyleSheet("color:#ecf0f1; background:transparent;");

    auto *lblSub = new QLabel("  Alta, baja y modificación · inventario.articulo", pageHeader);
    lblSub->setStyleSheet("color:#7f8c8d; font-size:10pt; background:transparent;");

    auto *hdrLay = new QVBoxLayout(pageHeader);
    hdrLay->setContentsMargins(16, 8, 16, 6);
    hdrLay->setSpacing(2);
    hdrLay->addWidget(lblTitulo);
    hdrLay->addWidget(lblSub);

    // ── Barra de herramientas ────────────────────────────────────────────────
    m_edtBuscar = new QLineEdit(this);
    m_edtBuscar->setPlaceholderText("🔍  Buscar por código o descripción...");
    m_edtBuscar->setClearButtonEnabled(true);
    m_edtBuscar->setMinimumHeight(36);
    m_edtBuscar->setStyleSheet(
        "QLineEdit {"
        "  border:2px solid #bdc3c7;"
        "  border-radius:6px;"
        "  padding:4px 12px;"
        "  font-size:12pt;"
        "  background:white;"
        "}"
        "QLineEdit:focus { border-color:#3498db; }");

    auto makeBtn = [](const QString &label, const QString &bg) -> QPushButton* {
        auto *b = new QPushButton(label);
        b->setMinimumHeight(36);
        b->setStyleSheet(
            QString("QPushButton { background:%1; color:white; padding:0 14px;"
                    "  border-radius:5px; font-size:12pt; }"
                    "QPushButton:hover { background:%1; opacity:0.85; }"
                    "QPushButton:pressed { padding-top:2px; }").arg(bg));
        return b;
    };

    m_btnNuevo    = makeBtn("+ Nuevo",          "#27ae60");
    m_btnEditar   = makeBtn("Editar",           "#2980b9");
    m_btnBarras   = makeBtn("Códigos de barra", "#8e44ad");
    m_btnEliminar = makeBtn("Eliminar",         "#e74c3c");

    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    toolbar->addWidget(m_edtBuscar);
    toolbar->addStretch();
    toolbar->addWidget(m_btnNuevo);
    toolbar->addWidget(m_btnEditar);
    toolbar->addWidget(m_btnBarras);
    toolbar->addWidget(m_btnEliminar);

    // ── Tabla ────────────────────────────────────────────────────────────────
    m_tabla = new QTableView(this);
    m_tabla->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tabla->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tabla->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tabla->setAlternatingRowColors(true);
    m_tabla->setSortingEnabled(true);
    m_tabla->horizontalHeader()->setStretchLastSection(true);
    m_tabla->horizontalHeader()->setMinimumHeight(44);
    m_tabla->verticalHeader()->setVisible(false);
    m_tabla->setShowGrid(false);

    m_tabla->horizontalHeader()->setStyleSheet(
        "QHeaderView::section {"
        "  background-color: #34495e;"
        "  color: #ecf0f1;"
        "  padding: 0 14px;"
        "  font-size: 11pt;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-right: 1px solid #2c3e50;"
        "}"
        "QHeaderView::section:last { border-right: none; }"
        "QHeaderView::section:hover { background-color: #3d566e; }");

    m_tabla->setStyleSheet(
        "QTableView {"
        "  background: #ffffff;"
        "  alternate-background-color: #f4f7fb;"
        "  border: none;"
        "  selection-background-color: #3498db;"
        "  selection-color: white;"
        "  font-size: 11pt;"
        "}"
        "QTableView::item { padding: 6px 10px; border-bottom: 1px solid #eaeef3; }"
        "QTableView::item:hover { background: #eaf4fd; }"
        "QTableView::item:selected { background: #3498db; color: white; }");

    // ── Layout principal ─────────────────────────────────────────────────────
    auto *body = new QWidget(this);
    body->setStyleSheet("background:#f5f7fa;");
    auto *bodyLay = new QVBoxLayout(body);
    bodyLay->setContentsMargins(14, 12, 14, 12);
    bodyLay->setSpacing(10);
    bodyLay->addLayout(toolbar);
    bodyLay->addWidget(m_tabla);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    lay->addWidget(pageHeader);
    lay->addWidget(body, 1);

    configurarModelo();

    connect(m_btnNuevo,    &QPushButton::clicked,   this, &wArticulos::nuevoArticulo);
    connect(m_btnEditar,   &QPushButton::clicked,   this, &wArticulos::editarArticulo);
    connect(m_btnEliminar, &QPushButton::clicked,   this, &wArticulos::eliminarArticulo);
    connect(m_btnBarras,   &QPushButton::clicked,   this, &wArticulos::gestionarBarras);
    connect(m_edtBuscar,   &QLineEdit::textChanged, this, &wArticulos::buscar);
    connect(m_tabla, &QTableView::doubleClicked, this, [this]{ editarArticulo(); });
}

void wArticulos::configurarModelo() {
    m_modelo = new QSqlRelationalTableModel(this);
    m_modelo->setTable("inventario.articulo");

    // Columnas: 0=art_id, 1=art_cat, 2=art_desc, 3=art_cmin,
    //           4=art_pre, 5=art_pneto, 6=art_imp, 7=art_umed, 8=art_cant
    m_modelo->setRelation(1, QSqlRelation("inventario.categoria", "cat_cod", "cat_desc"));
    m_modelo->setRelation(6, QSqlRelation("general.impuesto",     "imp_cod", "imp_desc"));

    m_modelo->setEditStrategy(QSqlRelationalTableModel::OnManualSubmit);
    m_modelo->setSort(2, Qt::AscendingOrder);
    m_modelo->select();

    m_modelo->setHeaderData(0, Qt::Horizontal, "Código");
    m_modelo->setHeaderData(1, Qt::Horizontal, "Categoría");
    m_modelo->setHeaderData(2, Qt::Horizontal, "Descripción");
    m_modelo->setHeaderData(3, Qt::Horizontal, "Cant.Mín");
    m_modelo->setHeaderData(4, Qt::Horizontal, "Precio");
    m_modelo->setHeaderData(5, Qt::Horizontal, "P.Neto");
    m_modelo->setHeaderData(6, Qt::Horizontal, "Impuesto");
    m_modelo->setHeaderData(7, Qt::Horizontal, "U.Med");
    m_modelo->setHeaderData(8, Qt::Horizontal, "Stock");

    m_tabla->setModel(m_modelo);
    m_tabla->setItemDelegate(new QSqlRelationalDelegate(m_tabla));
    m_tabla->resizeColumnsToContents();
}

void wArticulos::refrescar() {
    m_modelo->select();
    m_tabla->resizeColumnsToContents();
}

void wArticulos::nuevoArticulo() {
    DialogArticulo dlg(this);
    if (dlg.exec() == QDialog::Accepted) refrescar();
}

void wArticulos::editarArticulo() {
    const auto idx = m_tabla->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, "Aviso", "Seleccioná un artículo para editar.");
        return;
    }
    const QString artId = m_modelo->data(m_modelo->index(idx.row(), 0)).toString();
    DialogArticulo dlg(this);
    dlg.cargarParaEdicion(artId);
    if (dlg.exec() == QDialog::Accepted) refrescar();
}

void wArticulos::eliminarArticulo() {
    const auto idx = m_tabla->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, "Aviso", "Seleccioná un artículo para eliminar.");
        return;
    }
    const QString artId = m_modelo->data(m_modelo->index(idx.row(), 0)).toString();
    const QString desc  = m_modelo->data(m_modelo->index(idx.row(), 2)).toString();

    if (QMessageBox::question(this, "Confirmar eliminación",
            QString("¿Eliminar artículo '%1 — %2'?\n"
                    "Se eliminarán también todos sus códigos de barra.").arg(artId, desc),
            QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;

    QSqlQuery q;
    q.prepare("DELETE FROM inventario.barra WHERE articulo = :id");
    q.bindValue(":id", artId);
    q.exec();

    q.prepare("DELETE FROM inventario.articulo WHERE art_id = :id");
    q.bindValue(":id", artId);
    if (!q.exec())
        QMessageBox::critical(this, "Error", q.lastError().text());
    else
        refrescar();
}

void wArticulos::gestionarBarras() {
    const auto idx = m_tabla->currentIndex();
    if (!idx.isValid()) {
        QMessageBox::information(this, "Aviso", "Seleccioná un artículo primero.");
        return;
    }
    const QString artId = m_modelo->data(m_modelo->index(idx.row(), 0)).toString();
    DialogBarra dlg(artId, this);
    dlg.exec();
}

void wArticulos::buscar(const QString &texto) {
    if (texto.trimmed().isEmpty()) {
        m_modelo->setFilter("");
    } else {
        QString esc = texto;
        esc.replace("'", "''");
        m_modelo->setFilter(
            "art_id ILIKE '%" + esc + "%' OR art_desc ILIKE '%" + esc + "%'");
    }
    m_modelo->select();
}
