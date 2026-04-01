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

    ui->figure_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->figure_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->figure_tableView->setAlternatingRowColors(true);
    ui->figure_tableView->verticalHeader()->setVisible(false);
    ui->figure_tableView->horizontalHeader()->setStretchLastSection(false);
    ui->figure_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    ui->type_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->type_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->type_tableView->setAlternatingRowColors(true);
    ui->type_tableView->verticalHeader()->setVisible(false);
    ui->type_tableView->horizontalHeader()->setStretchLastSection(false);
    ui->type_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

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

    typeModel_->setHeaderData(0, Qt::Horizontal, "ID");
    typeModel_->setHeaderData(1, Qt::Horizontal, "Тип фигуры");

    figureModel_->setHeaderData(0, Qt::Horizontal, "ID");
    figureModel_->setHeaderData(1, Qt::Horizontal, "Тип фигуры");
    figureModel_->setHeaderData(2, Qt::Horizontal, "Цвет пера");
    figureModel_->setHeaderData(3, Qt::Horizontal, "Стиль пера");
    figureModel_->setHeaderData(4, Qt::Horizontal, "Толщина пера");
    figureModel_->setHeaderData(5, Qt::Horizontal, "Left");
    figureModel_->setHeaderData(6, Qt::Horizontal, "Top");
    figureModel_->setHeaderData(7, Qt::Horizontal, "Width");
    figureModel_->setHeaderData(8, Qt::Horizontal, "Height");

    ui->type_tableView->setModel(typeModel_);
    ui->figure_tableView->setModel(figureModel_);

    ui->figure_tableView->setItemDelegate(figureDelegate_);

    ui->type_tableView->horizontalHeader()->setStretchLastSection(false);
    ui->figure_tableView->horizontalHeader()->setStretchLastSection(false);

    ui->type_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    ui->figure_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);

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
