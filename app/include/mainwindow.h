#pragma once

#include <QMainWindow>
#include <QSqlDatabase>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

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
    QSqlDatabase db_;

    QSqlTableModel *typeModel_ = nullptr;
    QSqlRelationalTableModel *figureModel_ = nullptr;
};
