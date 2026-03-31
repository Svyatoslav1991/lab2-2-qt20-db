#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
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

    statusBar()->showMessage("Готово");
}

MainWindow::~MainWindow()
{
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
