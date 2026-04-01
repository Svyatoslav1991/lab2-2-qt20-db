#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "dbmanager.h"
#include "mydelegate.h"

#include <QAction>
#include <QDebug>
#include <QHeaderView>
#include <QSqlError>
#include <QSqlRelation>
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QSqlTableModel>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , dbManager_(new DBmanager)
    , figureDelegate_(new MyDelegate(this))
{
    ui->setupUi(this);

    connect(ui->CreateConnection_action, &QAction::triggered,
            this, &MainWindow::createConnection);

    connect(ui->CloseConnection_action, &QAction::triggered,
            this, &MainWindow::closeConnection);

    connect(ui->CreateTables_action, &QAction::triggered,
            this, &MainWindow::createTables);

    connect(ui->CreateModels_action, &QAction::triggered,
            this, &MainWindow::createModels);

    connect(ui->Query_action, &QAction::triggered,
            this, &MainWindow::query);

    statusBar()->showMessage("Готово");
}

MainWindow::~MainWindow()
{
    delete figureModel_;
    delete typeModel_;
    delete dbManager_;
    delete ui;
}

void MainWindow::createConnection()
{
    if (!dbManager_->createConnection()) {
        qDebug() << "Create connection error:" << dbManager_->lastErrorText();
        statusBar()->showMessage("Ошибка создания соединения");
        return;
    }

    statusBar()->showMessage("Соединение с БД открыто");
}

void MainWindow::closeConnection()
{
    dbManager_->closeConnection();
    statusBar()->showMessage("Соединение с БД закрыто");
}

void MainWindow::createTables()
{
    if (!dbManager_->createTables()) {
        qDebug() << "Create tables error:" << dbManager_->lastErrorText();
        statusBar()->showMessage("Ошибка создания таблиц");
        return;
    }

    statusBar()->showMessage("Таблицы type и figure созданы");
}

void MainWindow::createModels()
{
    if (!dbManager_->isValid()) {
        statusBar()->showMessage("Сначала создайте соединение");
        return;
    }

    delete figureModel_;
    figureModel_ = nullptr;

    delete typeModel_;
    typeModel_ = nullptr;

    typeModel_ = new QSqlTableModel(this, dbManager_->database());
    typeModel_->setTable("type");

    if (!typeModel_->select()) {
        qDebug() << "typeModel select error:" << typeModel_->lastError().text();
        statusBar()->showMessage("Не удалось создать модель type");
        return;
    }

    figureModel_ = new QSqlRelationalTableModel(this, dbManager_->database());
    figureModel_->setTable("figure");
    figureModel_->setRelation(1, QSqlRelation("type", "id", "type_name"));

    if (!figureModel_->select()) {
        qDebug() << "figureModel select error:" << figureModel_->lastError().text();
        statusBar()->showMessage("Не удалось создать модель figure");
        return;
    }

    typeModel_->setHeaderData(0, Qt::Horizontal, "id");
    typeModel_->setHeaderData(1, Qt::Horizontal, "type_name");

    figureModel_->setHeaderData(0, Qt::Horizontal, "id");
    figureModel_->setHeaderData(1, Qt::Horizontal, "id_type");
    figureModel_->setHeaderData(2, Qt::Horizontal, "pencolor");
    figureModel_->setHeaderData(3, Qt::Horizontal, "penstyle");
    figureModel_->setHeaderData(4, Qt::Horizontal, "penwidth");
    figureModel_->setHeaderData(5, Qt::Horizontal, "left");
    figureModel_->setHeaderData(6, Qt::Horizontal, "top");
    figureModel_->setHeaderData(7, Qt::Horizontal, "width");
    figureModel_->setHeaderData(8, Qt::Horizontal, "height");

    ui->type_tableView->setModel(typeModel_);
    ui->figure_tableView->setModel(figureModel_);

    ui->figure_tableView->setItemDelegate(figureDelegate_);

    ui->type_tableView->horizontalHeader()->setStretchLastSection(true);
    ui->figure_tableView->horizontalHeader()->setStretchLastSection(true);

    ui->type_tableView->resizeColumnsToContents();
    ui->figure_tableView->resizeColumnsToContents();

    statusBar()->showMessage("Модели созданы");
}

void MainWindow::query()
{
    if (!dbManager_->fillDemoData()) {
        qDebug() << "Fill demo data error:" << dbManager_->lastErrorText();
        statusBar()->showMessage("Ошибка заполнения таблиц");
        return;
    }

    if (typeModel_ != nullptr) {
        typeModel_->select();
        ui->type_tableView->resizeColumnsToContents();
    }

    if (figureModel_ != nullptr) {
        figureModel_->select();
        ui->figure_tableView->resizeColumnsToContents();
    }

    statusBar()->showMessage("Тестовые данные добавлены");
}
