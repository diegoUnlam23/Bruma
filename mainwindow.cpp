#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "warticulos.h"
#include "wfactura.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QFrame>
#include <QFont>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    setWindowTitle("BRUMA — Sistema de Gestión");

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QHBoxLayout *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ─── Sidebar ──────────────────────────────────────────────────────────────
    QWidget *side = new QWidget(this);
    side->setFixedWidth(230);
    side->setStyleSheet("background:#1e2a38;");

    QLabel *brand = new QLabel("BRUMA", side);
    brand->setAlignment(Qt::AlignCenter);
    brand->setFixedHeight(84);
    QFont fBrand;
    fBrand.setPointSize(24);
    fBrand.setBold(true);
    brand->setFont(fBrand);
    brand->setStyleSheet(
        "color:#1abc9c;"
        "background:#141e27;"
        "letter-spacing:6px;");

    QFrame *gradLine = new QFrame(side);
    gradLine->setFixedHeight(3);
    gradLine->setStyleSheet(
        "background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "stop:0 #1abc9c, stop:0.5 #3498db, stop:1 #1abc9c);");

    sideBar = new QListWidget(side);
    sideBar->setFrameShape(QFrame::NoFrame);
    sideBar->setFocusPolicy(Qt::NoFocus);
    QFont fSide;
    fSide.setPointSize(13);
    sideBar->setFont(fSide);
    sideBar->setStyleSheet(R"(
        QListWidget {
            background: #1e2a38;
            border: none;
            outline: none;
            padding-top: 14px;
        }
        QListWidget::item {
            color: #8fa8c0;
            padding: 16px 12px 16px 22px;
            border-left: 4px solid transparent;
            margin: 3px 8px;
            border-radius: 6px;
        }
        QListWidget::item:hover {
            background: #263d52;
            color: #ecf0f1;
            border-left: 4px solid #3498db;
        }
        QListWidget::item:selected {
            background: #1f4e79;
            color: #ffffff;
            border-left: 4px solid #1abc9c;
        }
    )");

    sideBar->addItem("📦   Productos");
    sideBar->addItem("🧾   Nueva Venta");

    QVBoxLayout *sideLay = new QVBoxLayout(side);
    sideLay->setContentsMargins(0, 0, 0, 0);
    sideLay->setSpacing(0);
    sideLay->addWidget(brand);
    sideLay->addWidget(gradLine);
    sideLay->addWidget(sideBar);
    sideLay->addStretch();

    // ─── Content stack ────────────────────────────────────────────────────────
    stackedWidget = new QStackedWidget(this);
    stackedWidget->addWidget(new wArticulos(this)); // índice 0
    stackedWidget->addWidget(new wFactura(this));   // índice 1

    root->addWidget(side);
    root->addWidget(stackedWidget, 1);

    connect(sideBar, &QListWidget::currentRowChanged,
            stackedWidget, &QStackedWidget::setCurrentIndex);
    sideBar->setCurrentRow(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}
