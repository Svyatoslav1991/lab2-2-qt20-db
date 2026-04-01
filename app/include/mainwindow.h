#pragma once

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class DBmanager;
class MyDelegate;
class QSqlTableModel;
class QSqlRelationalTableModel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void createConnection();
    void closeConnection();
    void createTables();
    void createModels();
    void query();

private:
    Ui::MainWindow *ui = nullptr;

    DBmanager* dbManager_ = nullptr;
    QSqlTableModel *typeModel_ = nullptr;
    QSqlRelationalTableModel *figureModel_ = nullptr;
    MyDelegate* figureDelegate_ = nullptr;
};
