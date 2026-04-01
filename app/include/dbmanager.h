#pragma once

#include <QSqlDatabase>
#include <QString>

class DBmanager
{
public:
    DBmanager() = default;
    ~DBmanager();

    bool createConnection();
    void closeConnection();

    bool createTables();
    bool fillDemoData();

    bool isValid() const;
    bool isOpen() const;

    QSqlDatabase database() const;
    QString lastErrorText() const;

private:
    bool ensureOpen();

private:
    QSqlDatabase db_;
    QString connectionName_ = "lab2_relation_connection";
    QString databaseFileName_ = "lab2_qt20_relation.sqlite";
};
