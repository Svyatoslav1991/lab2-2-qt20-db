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

/**
 * @file mainwindow.cpp
 * @brief Реализация главного окна приложения для работы с реляционной БД фигур.
 */

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , dbManager_(new DBmanager)
    , figureDelegate_(new MyDelegate(this))
{
    ui->setupUi(this);

    /**
     * @details
     * Таблица `figure_tableView` отображает подчинённую таблицу `figure`,
     * поэтому для неё настраиваются:
     * - выбор строки целиком;
     * - одиночное выделение;
     * - чередование цветов строк;
     * - скрытие вертикального заголовка;
     * - начальный режим автоматического подбора ширины колонок.
     */
    ui->figure_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->figure_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->figure_tableView->setAlternatingRowColors(true);
    ui->figure_tableView->verticalHeader()->setVisible(false);
    ui->figure_tableView->horizontalHeader()->setStretchLastSection(false);
    ui->figure_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    /**
     * @details
     * Таблица `type_tableView` отображает главную таблицу `type`,
     * поэтому для неё применяются те же базовые настройки представления.
     */
    ui->type_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->type_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->type_tableView->setAlternatingRowColors(true);
    ui->type_tableView->verticalHeader()->setVisible(false);
    ui->type_tableView->horizontalHeader()->setStretchLastSection(false);
    ui->type_tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    /**
     * @details
     * Связывание команд меню с обработчиками окна.
     * Каждое действие меню соответствует отдельному слоту:
     * - создание соединения;
     * - закрытие соединения;
     * - создание таблиц;
     * - создание моделей;
     * - заполнение демонстрационными данными.
     */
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

    /**
     * @details
     * Перед созданием новых моделей старые экземпляры удаляются.
     * Это позволяет безопасно пересоздавать модели при повторном вызове
     * команды `Create models`.
     */
    delete figureModel_;
    figureModel_ = nullptr;

    delete typeModel_;
    typeModel_ = nullptr;

    /**
     * @details
     * Создание модели главной таблицы `type`.
     * Эта модель используется для отображения справочника типов фигур.
     */
    typeModel_ = new QSqlTableModel(this, dbManager_->database());
    typeModel_->setTable("type");

    if (!typeModel_->select()) {
        qDebug() << "typeModel select error:" << typeModel_->lastError().text();
        statusBar()->showMessage("Не удалось создать модель type");
        return;
    }

    /**
     * @details
     * Создание реляционной модели подчинённой таблицы `figure`.
     * Здесь же задаётся отношение между:
     * - колонкой `id_type` таблицы `figure`;
     * - ключевым полем `id` таблицы `type`;
     * - отображаемым полем `type_name`.
     *
     * Благодаря этому в представлении будет показано имя типа фигуры,
     * а не его числовой идентификатор.
     */
    figureModel_ = new QSqlRelationalTableModel(this, dbManager_->database());
    figureModel_->setTable("figure");
    figureModel_->setRelation(1, QSqlRelation("type", "id", "type_name"));

    if (!figureModel_->select()) {
        qDebug() << "figureModel select error:" << figureModel_->lastError().text();
        statusBar()->showMessage("Не удалось создать модель figure");
        return;
    }

    /**
     * @details
     * Настройка текстов заголовков столбцов для более удобного отображения
     * в пользовательском интерфейсе.
     */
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

    /**
     * @details
     * Привязка моделей к соответствующим таблицам интерфейса:
     * - `typeModel_` отображается в `type_tableView`;
     * - `figureModel_` отображается в `figure_tableView`.
     */
    ui->type_tableView->setModel(typeModel_);
    ui->figure_tableView->setModel(figureModel_);

    /**
     * @details
     * Назначение пользовательского делегата таблице фигур.
     * Делегат обеспечивает:
     * - отображение цвета пера;
     * - редактирование цвета через диалог выбора цвета;
     * - отображение и редактирование стиля пера.
     */
    ui->figure_tableView->setItemDelegate(figureDelegate_);

    /**
     * @details
     * После привязки моделей включается интерактивный режим ширины столбцов,
     * чтобы пользователь мог изменять размеры колонок вручную.
     * Затем выполняется начальный подбор ширины по содержимому.
     */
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

    /**
     * @details
     * После успешного заполнения БД демонстрационными данными
     * уже созданные модели перечитывают содержимое таблиц через `select()`,
     * чтобы обновить отображение на форме без пересоздания моделей.
     */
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
