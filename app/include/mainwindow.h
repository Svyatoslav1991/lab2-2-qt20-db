#pragma once

#include <QMainWindow>
#include <QSqlDatabase>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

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

private:
    Ui::MainWindow *ui = nullptr;
    QSqlDatabase db_;
};
