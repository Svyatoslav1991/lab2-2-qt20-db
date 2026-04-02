/**
 * @file test_mainwindow.cpp
 * @brief Юнит- и интеграционные тесты для класса MainWindow.
 *
 * @details
 * Данный набор тестов покрывает наблюдаемое поведение главного окна
 * приложения `lab2_qt20_db`.
 *
 * Проверяются следующие сценарии:
 * - базовая инициализация интерфейса в конструкторе;
 * - корректная настройка таблиц `figure_tableView` и `type_tableView`;
 * - наличие и работоспособность действий меню;
 * - создание и закрытие соединения с БД через слоты окна;
 * - создание таблиц через `DBmanager`;
 * - создание SQL-моделей и их привязка к `QTableView`;
 * - установка реляционной связи для таблицы `figure`;
 * - установка пользовательского делегата `MyDelegate`;
 * - повторное пересоздание моделей;
 * - заполнение БД демонстрационными данными;
 * - обновление моделей после заполнения;
 * - удаление SQL-соединения в деструкторе окна.
 *
 * В тестах используется реальная SQLite-база данных, создаваемая в каталоге
 * исполняемого файла тестов. Это позволяет проверить реальную интеграцию
 * `MainWindow`, `DBmanager`, `QSqlTableModel` и `QSqlRelationalTableModel`.
 */

#include <QtTest/QtTest>

#include <QAction>
#include <QCoreApplication>
#include <QFile>
#include <QHeaderView>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlRelation>
#include <QSqlRelationalTableModel>
#include <QSqlTableModel>
#include <QStatusBar>
#include <QTableView>

#include "mainwindow.h"
#include "mydelegate.h"

namespace
{
/**
 * @brief Имя SQL-соединения, используемого `DBmanager`.
 *
 * @details
 * Значение дублируется в тестах осознанно, так как оно является частью
 * наблюдаемого поведения системы: именно это соединение должно появляться
 * и исчезать в реестре `QSqlDatabase`.
 */
constexpr auto kConnectionName = "lab2_relation_connection";

/**
 * @brief Имя SQLite-файла, создаваемого `DBmanager`.
 */
constexpr auto kDatabaseFileName = "lab2_qt20_relation.sqlite";

/**
 * @brief Возвращает абсолютный путь к тестовой базе данных.
 *
 * @return Абсолютный путь к SQLite-файлу.
 */
QString databaseFilePath()
{
    return QCoreApplication::applicationDirPath() + "/" + QString::fromLatin1(kDatabaseFileName);
}

/**
 * @brief Закрывает и удаляет именованное SQL-соединение при его наличии.
 *
 * @details
 * Функция используется для жёсткой очистки тестового окружения между кейсами.
 *
 * @warning
 * Перед вызовом не должно оставаться активных объектов `QSqlQuery`,
 * `QSqlTableModel`, `QSqlRelationalTableModel` или дополнительных оболочек
 * `QSqlDatabase`, ссылающихся на удаляемое соединение.
 */
void removeNamedConnectionIfExists()
{
    if (!QSqlDatabase::contains(kConnectionName)) {
        return;
    }

    QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
    if (db.isValid() && db.isOpen()) {
        db.close();
    }

    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(kConnectionName);
}

/**
 * @brief Удаляет файл тестовой SQLite-базы данных при его наличии.
 */
void removeDatabaseFileIfExists()
{
    QFile::remove(databaseFilePath());
}

/**
 * @brief Полностью очищает SQL-окружение тестов.
 *
 * @details
 * Очистка выполняется в безопасном порядке:
 * - сначала удаляется соединение из реестра Qt SQL;
 * - затем удаляется файл базы данных.
 */
void resetDatabaseEnvironment()
{
    removeNamedConnectionIfExists();
    removeDatabaseFileIfExists();
}

/**
 * @brief Ищет в окне дочернюю таблицу `QTableView` по `objectName`.
 *
 * @param window     Главное окно приложения.
 * @param objectName Имя объекта из `.ui`.
 * @return Найденный `QTableView` либо `nullptr`.
 */
QTableView* findTableView(MainWindow& window, const char* objectName)
{
    return window.findChild<QTableView*>(QString::fromLatin1(objectName));
}

/**
 * @brief Ищет в окне действие `QAction` по `objectName`.
 *
 * @param window     Главное окно приложения.
 * @param objectName Имя действия из `.ui`.
 * @return Найденный `QAction` либо `nullptr`.
 */
QAction* findAction(MainWindow& window, const char* objectName)
{
    return window.findChild<QAction*>(QString::fromLatin1(objectName));
}
} // namespace

/**
 * @brief Набор тестов для класса MainWindow.
 *
 * @details
 * Тестовый класс проверяет внешний контракт окна:
 * - изменение сообщения в строке состояния;
 * - создание и конфигурацию моделей;
 * - поведение пунктов меню;
 * - корректную интеграцию с БД и делегатом.
 *
 * Приватные поля и методы окна не тестируются напрямую. Проверка строится
 * только через публично наблюдаемое поведение интерфейса и объектов Qt.
 */
class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    /**
     * @brief Проверяет доступность драйвера SQLite перед запуском тестов.
     */
    void initTestCase();

    /**
     * @brief Очищает тестовое окружение перед каждым тестом.
     */
    void init();

    /**
     * @brief Очищает тестовое окружение после каждого теста.
     */
    void cleanup();

    /**
     * @brief Проверяет корректную инициализацию окна в конструкторе.
     *
     * @details
     * Тест проверяет:
     * - наличие обеих таблиц интерфейса;
     * - наличие основных действий меню;
     * - начальное сообщение в `statusBar()`;
     * - базовые параметры отображения таблиц.
     */
    void constructor_initializesViewsActionsAndReadyStatus();

    /**
     * @brief Проверяет создание соединения через действие меню.
     *
     * @details
     * После срабатывания действия:
     * - в реестре Qt должно появиться именованное соединение;
     * - соединение должно быть открыто;
     * - строка состояния должна сообщать об успехе.
     */
    void createConnection_action_opensDatabaseAndUpdatesStatus();

    /**
     * @brief Проверяет закрытие соединения через действие меню.
     *
     * @details
     * После закрытия:
     * - соединение должно остаться зарегистрированным;
     * - физически оно должно быть закрыто;
     * - строка состояния должна содержать сообщение об успешном закрытии.
     */
    void closeConnection_action_closesDatabaseAndUpdatesStatus();

    /**
     * @brief Проверяет сообщение об ошибке при создании таблиц без соединения.
     */
    void createTables_withoutConnection_showsErrorStatus();

    /**
     * @brief Проверяет успешное создание таблиц после открытия соединения.
     *
     * @details
     * Дополнительно проверяется фактическое наличие таблиц `type` и `figure`
     * в SQLite-базе.
     */
    void createTables_afterConnection_createsSchemaAndUpdatesStatus();

    /**
     * @brief Проверяет подсказку пользователю при создании моделей без соединения.
     */
    void createModels_withoutConnection_showsHintStatus();

    /**
     * @brief Проверяет ошибку создания моделей, если таблицы ещё не созданы.
     *
     * @details
     * Окно должно попытаться создать модель `type`, получить ошибку `select()`
     * и сообщить пользователю о невозможности создания модели.
     */
    void createModels_withoutTables_showsErrorStatus();

    /**
     * @brief Проверяет успешное создание и настройку моделей.
     *
     * @details
     * После выполнения должны быть проверены:
     * - привязка `QSqlTableModel` к `type_tableView`;
     * - привязка `QSqlRelationalTableModel` к `figure_tableView`;
     * - настройка relation для поля `figure.id_type`;
     * - тексты заголовков;
     * - установка делегата `MyDelegate`;
     * - переключение режима ширины колонок в `Interactive`.
     */
    void createModels_afterSchemaCreation_bindsConfiguredModelsToViews();

    /**
     * @brief Проверяет безопасное пересоздание моделей при повторном вызове.
     *
     * @details
     * Повторный вызов команды `CreateModels` должен удалять прежние модели
     * и создавать новые экземпляры без ошибок.
     */
    void createModels_secondCall_recreatesModels();

    /**
     * @brief Проверяет ошибку заполнения БД без созданных таблиц.
     */
    void query_withoutTables_showsErrorStatus();

    /**
     * @brief Проверяет успешное заполнение БД демоданными без созданных моделей.
     *
     * @details
     * Этот сценарий важен, так как `query()` не требует обязательного
     * существования моделей и должен работать даже до их создания.
     */
    void query_afterSchemaCreation_withoutModels_fillsDatabaseAndUpdatesStatus();

    /**
     * @brief Проверяет полный сценарий заполнения БД и обновления уже созданных моделей.
     *
     * @details
     * Проверяется:
     * - успешное сообщение в строке состояния;
     * - количество строк в обеих моделях;
     * - отображение relation-поля `id_type` как имени типа фигуры.
     */
    void query_afterModelsCreation_refreshesBoundModels();

    /**
     * @brief Проверяет удаление SQL-соединения в деструкторе окна.
     *
     * @details
     * Поскольку `MainWindow` владеет `DBmanager`, уничтожение окна должно
     * приводить к удалению соединения из реестра `QSqlDatabase`.
     */
    void destructor_removesDatabaseConnection();
};

void TestMainWindow::initTestCase()
{
    QVERIFY2(QSqlDatabase::isDriverAvailable("QSQLITE"),
             "SQLite driver QSQLITE is not available");
}

void TestMainWindow::init()
{
    resetDatabaseEnvironment();
}

void TestMainWindow::cleanup()
{
    resetDatabaseEnvironment();
}

void TestMainWindow::constructor_initializesViewsActionsAndReadyStatus()
{
    MainWindow window;

    auto* figureView = findTableView(window, "figure_tableView");
    auto* typeView = findTableView(window, "type_tableView");

    QVERIFY(figureView != nullptr);
    QVERIFY(typeView != nullptr);

    QVERIFY(findAction(window, "CreateConnection_action") != nullptr);
    QVERIFY(findAction(window, "CloseConnection_action") != nullptr);
    QVERIFY(findAction(window, "CreateTables_action") != nullptr);
    QVERIFY(findAction(window, "CreateModels_action") != nullptr);
    QVERIFY(findAction(window, "Query_action") != nullptr);

    QVERIFY(window.statusBar() != nullptr);
    QCOMPARE(window.statusBar()->currentMessage(), QString("Готово"));

    QCOMPARE(figureView->selectionBehavior(), QAbstractItemView::SelectRows);
    QCOMPARE(figureView->selectionMode(), QAbstractItemView::SingleSelection);
    QVERIFY(figureView->alternatingRowColors());
    QVERIFY(!figureView->verticalHeader()->isVisible());
    QCOMPARE(figureView->horizontalHeader()->sectionResizeMode(0), QHeaderView::ResizeToContents);

    QCOMPARE(typeView->selectionBehavior(), QAbstractItemView::SelectRows);
    QCOMPARE(typeView->selectionMode(), QAbstractItemView::SingleSelection);
    QVERIFY(typeView->alternatingRowColors());
    QVERIFY(!typeView->verticalHeader()->isVisible());
    QCOMPARE(typeView->horizontalHeader()->sectionResizeMode(0), QHeaderView::ResizeToContents);
}

void TestMainWindow::createConnection_action_opensDatabaseAndUpdatesStatus()
{
    MainWindow window;

    auto* action = findAction(window, "CreateConnection_action");
    QVERIFY(action != nullptr);

    action->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Соединение с БД открыто"));
    QVERIFY(QSqlDatabase::contains(kConnectionName));

    const QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
    QVERIFY(db.isValid());
    QVERIFY(db.isOpen());
    QCOMPARE(db.databaseName(), databaseFilePath());
}

void TestMainWindow::closeConnection_action_closesDatabaseAndUpdatesStatus()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* closeConnectionAction = findAction(window, "CloseConnection_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(closeConnectionAction != nullptr);

    createConnectionAction->trigger();
    QVERIFY(QSqlDatabase::contains(kConnectionName));

    closeConnectionAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Соединение с БД закрыто"));

    const QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
    QVERIFY(db.isValid());
    QVERIFY(!db.isOpen());
}

void TestMainWindow::createTables_withoutConnection_showsErrorStatus()
{
    MainWindow window;

    auto* action = findAction(window, "CreateTables_action");
    QVERIFY(action != nullptr);

    action->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Ошибка создания таблиц"));
}

void TestMainWindow::createTables_afterConnection_createsSchemaAndUpdatesStatus()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* createTablesAction = findAction(window, "CreateTables_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(createTablesAction != nullptr);

    createConnectionAction->trigger();
    createTablesAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Таблицы type и figure созданы"));

    const QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
    QVERIFY(db.isValid());
    QVERIFY(db.isOpen());

    const QStringList tables = db.tables();
    QVERIFY(tables.contains("type"));
    QVERIFY(tables.contains("figure"));
}

void TestMainWindow::createModels_withoutConnection_showsHintStatus()
{
    MainWindow window;

    auto* action = findAction(window, "CreateModels_action");
    QVERIFY(action != nullptr);

    action->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Сначала создайте соединение"));
}

void TestMainWindow::createModels_withoutTables_showsErrorStatus()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* createModelsAction = findAction(window, "CreateModels_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(createModelsAction != nullptr);

    createConnectionAction->trigger();
    createModelsAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Не удалось создать модель type"));

    auto* figureView = findTableView(window, "figure_tableView");
    auto* typeView = findTableView(window, "type_tableView");

    QVERIFY(figureView != nullptr);
    QVERIFY(typeView != nullptr);

    QVERIFY(typeView->model() == nullptr);
    QVERIFY(figureView->model() == nullptr);
}

void TestMainWindow::createModels_afterSchemaCreation_bindsConfiguredModelsToViews()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* createTablesAction = findAction(window, "CreateTables_action");
    auto* createModelsAction = findAction(window, "CreateModels_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(createTablesAction != nullptr);
    QVERIFY(createModelsAction != nullptr);

    createConnectionAction->trigger();
    createTablesAction->trigger();
    createModelsAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Модели созданы"));

    auto* figureView = findTableView(window, "figure_tableView");
    auto* typeView = findTableView(window, "type_tableView");

    QVERIFY(figureView != nullptr);
    QVERIFY(typeView != nullptr);

    auto* typeModel = qobject_cast<QSqlTableModel*>(typeView->model());
    auto* figureModel = qobject_cast<QSqlRelationalTableModel*>(figureView->model());

    QVERIFY(typeModel != nullptr);
    QVERIFY(figureModel != nullptr);

    QCOMPARE(typeModel->tableName(), QString("type"));
    QCOMPARE(figureModel->tableName(), QString("figure"));

    const QSqlRelation relation = figureModel->relation(1);
    QCOMPARE(relation.tableName(), QString("type"));
    QCOMPARE(relation.indexColumn(), QString("id"));
    QCOMPARE(relation.displayColumn(), QString("type_name"));

    QCOMPARE(typeModel->headerData(0, Qt::Horizontal).toString(), QString("ID"));
    QCOMPARE(typeModel->headerData(1, Qt::Horizontal).toString(), QString("Тип фигуры"));

    QCOMPARE(figureModel->headerData(0, Qt::Horizontal).toString(), QString("ID"));
    QCOMPARE(figureModel->headerData(1, Qt::Horizontal).toString(), QString("Тип фигуры"));
    QCOMPARE(figureModel->headerData(2, Qt::Horizontal).toString(), QString("Цвет пера"));
    QCOMPARE(figureModel->headerData(3, Qt::Horizontal).toString(), QString("Стиль пера"));
    QCOMPARE(figureModel->headerData(4, Qt::Horizontal).toString(), QString("Толщина пера"));
    QCOMPARE(figureModel->headerData(5, Qt::Horizontal).toString(), QString("Left"));
    QCOMPARE(figureModel->headerData(6, Qt::Horizontal).toString(), QString("Top"));
    QCOMPARE(figureModel->headerData(7, Qt::Horizontal).toString(), QString("Width"));
    QCOMPARE(figureModel->headerData(8, Qt::Horizontal).toString(), QString("Height"));

    auto* delegate = qobject_cast<MyDelegate*>(figureView->itemDelegate());
    QVERIFY(delegate != nullptr);

    QCOMPARE(typeView->horizontalHeader()->sectionResizeMode(0), QHeaderView::Interactive);
    QCOMPARE(figureView->horizontalHeader()->sectionResizeMode(0), QHeaderView::Interactive);
}

void TestMainWindow::createModels_secondCall_recreatesModels()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* createTablesAction = findAction(window, "CreateTables_action");
    auto* createModelsAction = findAction(window, "CreateModels_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(createTablesAction != nullptr);
    QVERIFY(createModelsAction != nullptr);

    createConnectionAction->trigger();
    createTablesAction->trigger();
    createModelsAction->trigger();

    auto* figureView = findTableView(window, "figure_tableView");
    auto* typeView = findTableView(window, "type_tableView");

    QVERIFY(figureView != nullptr);
    QVERIFY(typeView != nullptr);

    QAbstractItemModel* firstTypeModel = typeView->model();
    QAbstractItemModel* firstFigureModel = figureView->model();

    QVERIFY(firstTypeModel != nullptr);
    QVERIFY(firstFigureModel != nullptr);

    createModelsAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Модели созданы"));
    QVERIFY(typeView->model() != nullptr);
    QVERIFY(figureView->model() != nullptr);

    QVERIFY(typeView->model() != firstTypeModel);
    QVERIFY(figureView->model() != firstFigureModel);
}

void TestMainWindow::query_withoutTables_showsErrorStatus()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* queryAction = findAction(window, "Query_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(queryAction != nullptr);

    createConnectionAction->trigger();
    queryAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Ошибка заполнения таблиц"));
}

void TestMainWindow::query_afterSchemaCreation_withoutModels_fillsDatabaseAndUpdatesStatus()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* createTablesAction = findAction(window, "CreateTables_action");
    auto* queryAction = findAction(window, "Query_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(createTablesAction != nullptr);
    QVERIFY(queryAction != nullptr);

    createConnectionAction->trigger();
    createTablesAction->trigger();
    queryAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Тестовые данные добавлены"));

    const QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
    QVERIFY(db.isValid());
    QVERIFY(db.isOpen());

    QSqlQuery typeCountQuery(db);
    QVERIFY(typeCountQuery.exec("SELECT COUNT(*) FROM type;"));
    QVERIFY(typeCountQuery.next());
    QCOMPARE(typeCountQuery.value(0).toInt(), 3);

    QSqlQuery figureCountQuery(db);
    QVERIFY(figureCountQuery.exec("SELECT COUNT(*) FROM figure;"));
    QVERIFY(figureCountQuery.next());
    QCOMPARE(figureCountQuery.value(0).toInt(), 4);
}

void TestMainWindow::query_afterModelsCreation_refreshesBoundModels()
{
    MainWindow window;

    auto* createConnectionAction = findAction(window, "CreateConnection_action");
    auto* createTablesAction = findAction(window, "CreateTables_action");
    auto* createModelsAction = findAction(window, "CreateModels_action");
    auto* queryAction = findAction(window, "Query_action");

    QVERIFY(createConnectionAction != nullptr);
    QVERIFY(createTablesAction != nullptr);
    QVERIFY(createModelsAction != nullptr);
    QVERIFY(queryAction != nullptr);

    createConnectionAction->trigger();
    createTablesAction->trigger();
    createModelsAction->trigger();
    queryAction->trigger();

    QCOMPARE(window.statusBar()->currentMessage(), QString("Тестовые данные добавлены"));

    auto* figureView = findTableView(window, "figure_tableView");
    auto* typeView = findTableView(window, "type_tableView");

    QVERIFY(figureView != nullptr);
    QVERIFY(typeView != nullptr);

    auto* typeModel = qobject_cast<QSqlTableModel*>(typeView->model());
    auto* figureModel = qobject_cast<QSqlRelationalTableModel*>(figureView->model());

    QVERIFY(typeModel != nullptr);
    QVERIFY(figureModel != nullptr);

    QCOMPARE(typeModel->rowCount(), 3);
    QCOMPARE(figureModel->rowCount(), 4);

    QCOMPARE(typeModel->data(typeModel->index(0, 1), Qt::DisplayRole).toString(),
             QString("rectangle"));

    QCOMPARE(figureModel->data(figureModel->index(0, 1), Qt::DisplayRole).toString(),
             QString("rectangle"));
}

void TestMainWindow::destructor_removesDatabaseConnection()
{
    const QString connectionName = QString::fromLatin1(kConnectionName);

    {
        MainWindow window;

        auto* createConnectionAction = findAction(window, "CreateConnection_action");
        QVERIFY(createConnectionAction != nullptr);

        createConnectionAction->trigger();
        QVERIFY(QSqlDatabase::contains(connectionName));
    }

    QVERIFY(!QSqlDatabase::contains(connectionName));
}

QTEST_MAIN(TestMainWindow)
#include "test_mainwindow.moc"
