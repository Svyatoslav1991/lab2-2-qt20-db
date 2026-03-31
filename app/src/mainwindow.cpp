#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QCoreApplication>
#include <QDebug>
#include <QHeaderView>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRelation>
#include <QSqlRelationalDelegate>
#include <QSqlRelationalTableModel>
#include <QSqlTableModel>
#include <QStatusBar>

namespace
{
const char* kConnectionName = "lab2_relation_connection";
const char* kDatabaseFileName = "lab2_qt20_relation.sqlite";
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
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

    statusBar()->showMessage("Готово");
}

MainWindow::~MainWindow()
{
    delete figureModel_;
    delete typeModel_;

    if (db_.isValid() && db_.isOpen()) {
        db_.close();
    }

    delete ui;
}

void MainWindow::createConnection()
{
    if (QSqlDatabase::contains(kConnectionName)) {
        db_ = QSqlDatabase::database(kConnectionName);
    } else {
        db_ = QSqlDatabase::addDatabase("QSQLITE", kConnectionName);
    }

    if (!db_.isValid()) {
        qDebug() << "Connection is invalid";
        statusBar()->showMessage("Некорректное соединение с БД");
        return;
    }

    const QString dbPath =
        QCoreApplication::applicationDirPath() + "/" + kDatabaseFileName;

    db_.setDatabaseName(dbPath);

    if (!db_.open()) {
        qDebug() << "Open DB error:" << db_.lastError().text();
        statusBar()->showMessage("Ошибка открытия БД");
        return;
    }

    qDebug() << "Database opened:" << dbPath;
    statusBar()->showMessage("Соединение с БД открыто");
}

void MainWindow::closeConnection()
{
    if (!db_.isValid()) {
        qDebug() << "Connection was not created";
        statusBar()->showMessage("Соединение ещё не создано");
        return;
    }

    if (db_.isOpen()) {
        db_.close();
        qDebug() << "Database closed";
        statusBar()->showMessage("Соединение с БД закрыто");
    } else {
        qDebug() << "Database already closed";
        statusBar()->showMessage("Соединение уже закрыто");
    }
}

void MainWindow::createTables()
{
    if (!db_.isValid()) {
        qDebug() << "Connection is not created";
        statusBar()->showMessage("Сначала создайте соединение");
        return;
    }

    if (!db_.isOpen()) {
        if (!db_.open()) {
            qDebug() << "Open DB error:" << db_.lastError().text();
            statusBar()->showMessage("Не удалось открыть БД");
            return;
        }
    }

    QSqlQuery query(db_);

    const QString createTypeTable =
        "CREATE TABLE IF NOT EXISTS type ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "type_name VARCHAR"
        ");";

    if (!query.exec(createTypeTable)) {
        qDebug() << "Create table type error:" << query.lastError().text();
        statusBar()->showMessage("Ошибка создания таблицы type");
        return;
    }

    const QString createFigureTable =
        "CREATE TABLE IF NOT EXISTS figure ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "id_type INTEGER, "
        "pencolor VARCHAR, "
        "penstyle UNSIGNED, "
        "penwidth UNSIGNED, "
        "\"left\" INTEGER, "
        "top INTEGER, "
        "width UNSIGNED, "
        "height UNSIGNED, "
        "FOREIGN KEY(id_type) REFERENCES type(id)"
        ");";

    if (!query.exec(createFigureTable)) {
        qDebug() << "Create table figure error:" << query.lastError().text();
        statusBar()->showMessage("Ошибка создания таблицы figure");
        return;
    }

    qDebug() << "Tables in database:" << db_.tables();
    statusBar()->showMessage("Таблицы type и figure созданы");
}

void MainWindow::createModels()
{
    if (!db_.isValid()) {
        qDebug() << "Connection is not created";
        statusBar()->showMessage("Сначала создайте соединение");
        return;
    }

    if (!db_.isOpen()) {
        if (!db_.open()) {
            qDebug() << "Open DB error:" << db_.lastError().text();
            statusBar()->showMessage("Не удалось открыть БД");
            return;
        }
    }

    delete figureModel_;
    figureModel_ = nullptr;

    delete typeModel_;
    typeModel_ = nullptr;

    typeModel_ = new QSqlTableModel(this, db_);
    typeModel_->setTable("type");

    if (!typeModel_->select()) {
        qDebug() << "typeModel select error:" << typeModel_->lastError().text();
        statusBar()->showMessage("Не удалось создать модель type");
        return;
    }

    figureModel_ = new QSqlRelationalTableModel(this, db_);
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

    ui->figure_tableView->setItemDelegate(
        new QSqlRelationalDelegate(ui->figure_tableView));

    ui->type_tableView->horizontalHeader()->setStretchLastSection(true);
    ui->figure_tableView->horizontalHeader()->setStretchLastSection(true);

    ui->type_tableView->resizeColumnsToContents();
    ui->figure_tableView->resizeColumnsToContents();

    statusBar()->showMessage("Модели созданы");
    qDebug() << "Models created successfully";
}
