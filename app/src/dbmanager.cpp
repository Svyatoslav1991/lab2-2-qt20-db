#include "dbmanager.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QDebug>

/**
 * @file dbmanager.cpp
 * @brief Реализация класса DBmanager.
 */

DBmanager::~DBmanager()
{
    if (db_.isValid()) {
        const QString connName = db_.connectionName();
        if (db_.isOpen()) {
            db_.close();
        }
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(connName);
    }
}

bool DBmanager::createConnection()
{
    if (QSqlDatabase::contains(connectionName_)) {
        db_ = QSqlDatabase::database(connectionName_);
    } else {
        db_ = QSqlDatabase::addDatabase("QSQLITE", connectionName_);
    }

    if (!db_.isValid()) {
        return false;
    }

    const QString dbPath =
        QCoreApplication::applicationDirPath() + "/" + databaseFileName_;

    db_.setDatabaseName(dbPath);

    if (!db_.open()) {
        return false;
    }

    return true;
}

void DBmanager::closeConnection()
{
    if (db_.isValid() && db_.isOpen()) {
        db_.close();
    }
}

bool DBmanager::createTables()
{
    if (!ensureOpen()) {
        return false;
    }

    QSqlQuery query(db_);

    const QString createTypeTable =
        "CREATE TABLE IF NOT EXISTS type ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "type_name VARCHAR"
        ");";

    if (!query.exec(createTypeTable)) {
        return false;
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
        return false;
    }

    return true;
}

bool DBmanager::fillDemoData()
{
    if (!ensureOpen()) {
        return false;
    }

    QSqlQuery query(db_);

    if (!db_.transaction()) {
        return false;
    }

    if (!query.exec("DELETE FROM figure")) {
        db_.rollback();
        return false;
    }

    if (!query.exec("DELETE FROM type")) {
        db_.rollback();
        return false;
    }

    query.exec("DELETE FROM sqlite_sequence WHERE name='figure'");
    query.exec("DELETE FROM sqlite_sequence WHERE name='type'");

    if (!query.prepare("INSERT INTO type (type_name) VALUES (?)")) {
        db_.rollback();
        return false;
    }

    const QStringList typeNames = {
        "rectangle",
        "ellipse",
        "triangle"
    };

    for (const QString &typeName : typeNames) {
        query.bindValue(0, typeName);

        if (!query.exec()) {
            db_.rollback();
            return false;
        }
    }

    if (!query.prepare(
            "INSERT INTO figure ("
            "id_type, pencolor, penstyle, penwidth, \"left\", top, width, height"
            ") VALUES (?, ?, ?, ?, ?, ?, ?, ?)")) {
        db_.rollback();
        return false;
    }

    /**
     * @brief Локальная структура для описания одной демонстрационной фигуры.
     *
     * @details
     * Используется только внутри метода fillDemoData() как удобная форма
     * подготовки тестовых строк перед вставкой в таблицу `figure`.
     */
    struct FigureRow
    {
        int idType;         ///< Идентификатор типа фигуры из таблицы `type`.
        QString penColor;   ///< Цвет пера в строковом формате `#RRGGBB`.
        int penStyle;       ///< Стиль пера в виде целочисленного значения `Qt::PenStyle`.
        int penWidth;       ///< Толщина пера.
        int left;           ///< Координата X левого верхнего угла описанного прямоугольника.
        int top;            ///< Координата Y левого верхнего угла описанного прямоугольника.
        int width;          ///< Ширина описанного прямоугольника.
        int height;         ///< Высота описанного прямоугольника.
    };

    const QVector<FigureRow> rows = {
        {1, "#ff0000", 1, 2,  20,  20, 120,  80},
        {1, "#0000ff", 2, 1, 180,  40, 100,  60},
        {2, "#00aa00", 3, 3,  60, 140, 140, 100},
        {3, "#990099", 1, 2, 260, 160, 110,  90}
    };

    for (const FigureRow &row : rows) {
        query.bindValue(0, row.idType);
        query.bindValue(1, row.penColor);
        query.bindValue(2, row.penStyle);
        query.bindValue(3, row.penWidth);
        query.bindValue(4, row.left);
        query.bindValue(5, row.top);
        query.bindValue(6, row.width);
        query.bindValue(7, row.height);

        if (!query.exec()) {
            db_.rollback();
            return false;
        }
    }

    return db_.commit();
}

bool DBmanager::isValid() const
{
    return db_.isValid();
}

bool DBmanager::isOpen() const
{
    return db_.isOpen();
}

QSqlDatabase DBmanager::database() const
{
    return db_;
}

QString DBmanager::lastErrorText() const
{
    return db_.lastError().text();
}

bool DBmanager::ensureOpen()
{
    if (!db_.isValid()) {
        return false;
    }

    if (!db_.isOpen()) {
        return db_.open();
    }

    return true;
}
