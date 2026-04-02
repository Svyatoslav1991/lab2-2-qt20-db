/**
 * @file test_dbmanager.cpp
 * @brief Юнит-тесты для класса DBmanager.
 *
 * @details
 * Данный набор тестов проверяет корректность работы класса `DBmanager`,
 * инкапсулирующего доступ к SQLite-базе данных в приложении `lab2_qt20_db`.
 *
 * Покрываются следующие группы сценариев:
 * - создание и открытие именованного соединения SQLite;
 * - корректное закрытие соединения без удаления его из реестра Qt;
 * - создание таблиц `type` и `figure`;
 * - повторное открытие соединения через внутренний механизм `ensureOpen()`;
 * - транзакционное заполнение таблиц демонстрационными данными;
 * - повторное заполнение таблиц с очисткой данных и сбросом автоинкремента;
 * - возврат объекта `QSqlDatabase` наружу через `database()`;
 * - удаление соединения из реестра Qt в деструкторе `DBmanager`.
 *
 * В тестах используется реальная SQLite-база данных, создаваемая в каталоге
 * исполняемого тестового файла. Это позволяет проверять реальное поведение
 * SQL-запросов, схемы таблиц и содержимого данных без использования заглушек.
 *
 * @note
 * Класс `DBmanager` использует фиксированные:
 * - имя соединения `lab2_relation_connection`;
 * - имя файла БД `lab2_qt20_relation.sqlite`.
 *
 * Поэтому тесты обязаны тщательно очищать окружение между запусками:
 * - закрывать и удалять именованное соединение из Qt SQL;
 * - удалять файл SQLite-базы данных.
 */

#include <QtTest/QtTest>

#include <QCoreApplication>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QVector>

#include "dbmanager.h"

namespace
{
/**
 * @brief Имя соединения Qt SQL, используемое классом DBmanager.
 *
 * @details
 * Значение дублируется в тестах осознанно, так как оно является частью
 * наблюдаемого контракта реализации: именно по этому имени соединение
 * повторно получается из реестра Qt и удаляется в деструкторе.
 */
constexpr auto kConnectionName = "lab2_relation_connection";

/**
 * @brief Имя файла SQLite-базы данных, создаваемого классом DBmanager.
 */
constexpr auto kDatabaseFileName = "lab2_qt20_relation.sqlite";

/**
 * @brief Возвращает абсолютный путь к тестовой SQLite-базе данных.
 *
 * @details
 * Путь вычисляется по той же формуле, что и в `DBmanager::createConnection()`:
 * через каталог исполняемого файла приложения и фиксированное имя базы.
 *
 * @return Абсолютный путь к файлу тестовой базы данных.
 */
QString databaseFilePath()
{
    return QCoreApplication::applicationDirPath() + "/" + QString::fromLatin1(kDatabaseFileName);
}

/**
 * @brief Закрывает и удаляет именованное соединение из реестра Qt SQL.
 *
 * @details
 * Используется в тестах для принудительной очистки среды между кейсами.
 * Если соединение отсутствует, функция ничего не делает.
 *
 * @warning
 * Вызывать только тогда, когда не осталось активных объектов `QSqlQuery`
 * и копий `QSqlDatabase`, ссылающихся на это соединение.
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
 * 1. удаляется соединение из Qt SQL;
 * 2. удаляется файл SQLite-базы данных.
 */
void resetDatabaseEnvironment()
{
    removeNamedConnectionIfExists();
    removeDatabaseFileIfExists();
}

/**
 * @brief Возвращает список колонок таблицы через `PRAGMA table_info`.
 *
 * @param db        Открытое SQL-соединение.
 * @param tableName Имя таблицы.
 * @return Список имён колонок в порядке объявления.
 */
QStringList readTableColumns(QSqlDatabase db, const QString& tableName)
{
    QStringList columns;
    QSqlQuery query(db);

    if (!query.exec(QString("PRAGMA table_info(%1);").arg(tableName))) {
        return columns;
    }

    while (query.next()) {
        columns << query.value(1).toString();
    }

    return columns;
}

/**
 * @brief Выполняет SQL-запрос, возвращающий одно целочисленное значение.
 *
 * @param db  Открытое SQL-соединение.
 * @param sql SQL-запрос вида `SELECT COUNT(*) ...` или аналогичный.
 * @return Первое значение первой строки результата либо `-1` при ошибке.
 */
int readSingleInt(QSqlDatabase db, const QString& sql)
{
    QSqlQuery query(db);

    if (!query.exec(sql)) {
        return -1;
    }

    if (!query.next()) {
        return -1;
    }

    return query.value(0).toInt();
}

/**
 * @brief Структура ожидаемой строки таблицы `figure`.
 *
 * @details
 * Используется в тесте заполнения демонстрационных данных для компактной
 * и наглядной сверки ожидаемого содержимого таблицы `figure`.
 */
struct ExpectedFigureRow
{
    int idType;          ///< Идентификатор типа фигуры.
    QString penColor;    ///< Цвет пера.
    int penStyle;        ///< Стиль пера.
    int penWidth;        ///< Толщина пера.
    int left;            ///< Координата `left`.
    int top;             ///< Координата `top`.
    int width;           ///< Ширина.
    int height;          ///< Высота.
};
} // namespace

/**
 * @brief Набор юнит-тестов для класса DBmanager.
 *
 * @details
 * Тестовый класс проверяет как позитивные, так и негативные сценарии:
 * - работа методов без созданного соединения;
 * - корректная работа после создания соединения;
 * - корректное восстановление после закрытия соединения;
 * - фактическое содержимое схемы и данных в SQLite.
 */
class TestDBmanager : public QObject
{
    Q_OBJECT

private slots:
    /**
     * @brief Проверяет доступность драйвера SQLite перед запуском тестов.
     */
    void initTestCase();

    /**
     * @brief Выполняет очистку окружения перед каждым тестом.
     */
    void init();

    /**
     * @brief Выполняет очистку окружения после каждого теста.
     */
    void cleanup();

    /**
     * @brief Проверяет успешное создание и открытие соединения SQLite.
     *
     * @details
     * После вызова `createConnection()` должны выполняться условия:
     * - метод возвращает `true`;
     * - соединение корректно (`isValid() == true`);
     * - соединение открыто (`isOpen() == true`);
     * - имя соединения соответствует ожидаемому;
     * - имя файла базы данных соответствует ожидаемому пути.
     */
    void createConnection_opensValidNamedSQLiteConnection();

    /**
     * @brief Проверяет корректное закрытие соединения методом closeConnection().
     *
     * @details
     * После закрытия:
     * - объект соединения должен оставаться корректным;
     * - физическое соединение должно стать закрытым.
     *
     * Это соответствует контракту метода `closeConnection()`, который
     * закрывает БД, но не удаляет соединение из реестра Qt.
     */
    void closeConnection_closesOpenConnectionButKeepsItValid();

    /**
     * @brief Проверяет отказ создания таблиц без предварительного соединения.
     *
     * @details
     * Метод `createTables()` должен вернуть `false`, если внутреннее
     * соединение ещё не создано и `ensureOpen()` не может его восстановить.
     */
    void createTables_withoutConnection_returnsFalse();

    /**
     * @brief Проверяет создание таблиц `type` и `figure`.
     *
     * @details
     * Тест дополнительно сверяет:
     * - наличие обеих таблиц в базе;
     * - состав колонок таблицы `type`;
     * - состав колонок таблицы `figure`.
     */
    void createTables_createsExpectedSchema();

    /**
     * @brief Проверяет, что createTables() переоткрывает ранее закрытое соединение.
     *
     * @details
     * Сценарий косвенно проверяет работу приватного метода `ensureOpen()`.
     */
    void createTables_afterClose_reopensConnectionAndSucceeds();

    /**
     * @brief Проверяет идемпотентность createTables().
     *
     * @details
     * Повторный вызов `createTables()` должен завершаться успешно и не
     * разрушать ранее созданную схему.
     */
    void createTables_secondCall_stillSucceeds();

    /**
     * @brief Проверяет отказ заполнения демоданными без соединения.
     */
    void fillDemoData_withoutConnection_returnsFalse();

    /**
     * @brief Проверяет отказ заполнения демоданными без созданных таблиц.
     *
     * @details
     * Метод `fillDemoData()` предполагает существование таблиц `type` и `figure`.
     * Если схема не создана, тест ожидает возврат `false`.
     */
    void fillDemoData_withoutTables_returnsFalse();

    /**
     * @brief Проверяет успешное заполнение БД демонстрационными данными.
     *
     * @details
     * Тест проверяет:
     * - количество строк в таблицах;
     * - значения в таблице `type`;
     * - все строки таблицы `figure` по полям.
     */
    void fillDemoData_insertsExpectedRowsIntoTypeAndFigure();

    /**
     * @brief Проверяет переоткрытие соединения при fillDemoData() после closeConnection().
     *
     * @details
     * Сценарий также косвенно проверяет `ensureOpen()`.
     */
    void fillDemoData_afterClose_reopensConnectionAndSucceeds();

    /**
     * @brief Проверяет очистку таблиц и сброс автоинкремента при повторном заполнении.
     *
     * @details
     * После двух последовательных вызовов `fillDemoData()` должны выполняться условия:
     * - количество строк остаётся тем же;
     * - максимальный `id` соответствует размеру демонабора;
     * - данные не накапливаются.
     */
    void fillDemoData_secondCall_replacesDataAndResetsAutoincrement();

    /**
     * @brief Проверяет корректность объекта, возвращаемого методом database().
     *
     * @details
     * Возвращаемый объект должен ссылаться на то же именованное соединение и
     * указывать на тот же файл базы данных.
     */
    void database_returnsWrapperForCurrentConnection();

    /**
     * @brief Проверяет удаление соединения из реестра Qt в деструкторе DBmanager.
     *
     * @details
     * После уничтожения объекта `DBmanager` соединение с именем
     * `lab2_relation_connection` не должно больше присутствовать в реестре.
     */
    void destructor_removesConnectionFromQtRegistry();
};

void TestDBmanager::initTestCase()
{
    QVERIFY2(QSqlDatabase::isDriverAvailable("QSQLITE"),
             "SQLite driver QSQLITE is not available");
}

void TestDBmanager::init()
{
    resetDatabaseEnvironment();
}

void TestDBmanager::cleanup()
{
    resetDatabaseEnvironment();
}

void TestDBmanager::createConnection_opensValidNamedSQLiteConnection()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.isValid());
    QVERIFY(manager.isOpen());

    const QSqlDatabase db = manager.database();
    QVERIFY(db.isValid());
    QVERIFY(db.isOpen());

    QCOMPARE(db.connectionName(), QString::fromLatin1(kConnectionName));
    QCOMPARE(db.databaseName(), databaseFilePath());
}

void TestDBmanager::closeConnection_closesOpenConnectionButKeepsItValid()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.isValid());
    QVERIFY(manager.isOpen());

    manager.closeConnection();

    QVERIFY(manager.isValid());
    QVERIFY(!manager.isOpen());
}

void TestDBmanager::createTables_withoutConnection_returnsFalse()
{
    DBmanager manager;

    QVERIFY(!manager.createTables());
    QVERIFY(!manager.isValid());
    QVERIFY(!manager.isOpen());
}

void TestDBmanager::createTables_createsExpectedSchema()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.createTables());

    const QSqlDatabase db = manager.database();
    QVERIFY(db.isOpen());

    const QStringList tables = db.tables();
    QVERIFY(tables.contains("type"));
    QVERIFY(tables.contains("figure"));

    QCOMPARE(readTableColumns(db, "type"),
             QStringList({"id", "type_name"}));

    QCOMPARE(readTableColumns(db, "figure"),
             QStringList({"id",
                          "id_type",
                          "pencolor",
                          "penstyle",
                          "penwidth",
                          "left",
                          "top",
                          "width",
                          "height"}));
}

void TestDBmanager::createTables_afterClose_reopensConnectionAndSucceeds()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    manager.closeConnection();

    QVERIFY(!manager.isOpen());
    QVERIFY(manager.createTables());
    QVERIFY(manager.isOpen());
}

void TestDBmanager::createTables_secondCall_stillSucceeds()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.createTables());
    QVERIFY(manager.createTables());

    const QSqlDatabase db = manager.database();
    QVERIFY(db.tables().contains("type"));
    QVERIFY(db.tables().contains("figure"));
}

void TestDBmanager::fillDemoData_withoutConnection_returnsFalse()
{
    DBmanager manager;

    QVERIFY(!manager.fillDemoData());
    QVERIFY(!manager.isValid());
    QVERIFY(!manager.isOpen());
}

void TestDBmanager::fillDemoData_withoutTables_returnsFalse()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(!manager.fillDemoData());
}

void TestDBmanager::fillDemoData_insertsExpectedRowsIntoTypeAndFigure()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.createTables());
    QVERIFY(manager.fillDemoData());

    const QSqlDatabase db = manager.database();
    QVERIFY(db.isOpen());

    QCOMPARE(readSingleInt(db, "SELECT COUNT(*) FROM type;"), 3);
    QCOMPARE(readSingleInt(db, "SELECT COUNT(*) FROM figure;"), 4);

    {
        QSqlQuery query(db);
        QVERIFY(query.exec("SELECT id, type_name FROM type ORDER BY id;"));

        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 1);
        QCOMPARE(query.value(1).toString(), QString("rectangle"));

        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 2);
        QCOMPARE(query.value(1).toString(), QString("ellipse"));

        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 3);
        QCOMPARE(query.value(1).toString(), QString("triangle"));

        QVERIFY(!query.next());
    }

    {
        const QVector<ExpectedFigureRow> expectedRows = {
            {1, "#ff0000", 1, 2,  20,  20, 120,  80},
            {1, "#0000ff", 2, 1, 180,  40, 100,  60},
            {2, "#00aa00", 3, 3,  60, 140, 140, 100},
            {3, "#990099", 1, 2, 260, 160, 110,  90}
        };

        QSqlQuery query(db);
        QVERIFY(query.exec(
            "SELECT id_type, pencolor, penstyle, penwidth, "
            "\"left\", top, width, height "
            "FROM figure ORDER BY id;"));

        for (const ExpectedFigureRow& expected : expectedRows) {
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toInt(), expected.idType);
            QCOMPARE(query.value(1).toString(), expected.penColor);
            QCOMPARE(query.value(2).toInt(), expected.penStyle);
            QCOMPARE(query.value(3).toInt(), expected.penWidth);
            QCOMPARE(query.value(4).toInt(), expected.left);
            QCOMPARE(query.value(5).toInt(), expected.top);
            QCOMPARE(query.value(6).toInt(), expected.width);
            QCOMPARE(query.value(7).toInt(), expected.height);
        }

        QVERIFY(!query.next());
    }
}

void TestDBmanager::fillDemoData_afterClose_reopensConnectionAndSucceeds()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.createTables());

    manager.closeConnection();
    QVERIFY(!manager.isOpen());

    QVERIFY(manager.fillDemoData());
    QVERIFY(manager.isOpen());

    const QSqlDatabase db = manager.database();
    QCOMPARE(readSingleInt(db, "SELECT COUNT(*) FROM type;"), 3);
    QCOMPARE(readSingleInt(db, "SELECT COUNT(*) FROM figure;"), 4);
}

void TestDBmanager::fillDemoData_secondCall_replacesDataAndResetsAutoincrement()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());
    QVERIFY(manager.createTables());
    QVERIFY(manager.fillDemoData());
    QVERIFY(manager.fillDemoData());

    const QSqlDatabase db = manager.database();

    QCOMPARE(readSingleInt(db, "SELECT COUNT(*) FROM type;"), 3);
    QCOMPARE(readSingleInt(db, "SELECT COUNT(*) FROM figure;"), 4);

    QCOMPARE(readSingleInt(db, "SELECT MAX(id) FROM type;"), 3);
    QCOMPARE(readSingleInt(db, "SELECT MAX(id) FROM figure;"), 4);

    {
        QSqlQuery query(db);
        QVERIFY(query.exec("SELECT id, type_name FROM type ORDER BY id;"));

        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 1);
        QCOMPARE(query.value(1).toString(), QString("rectangle"));

        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 2);
        QCOMPARE(query.value(1).toString(), QString("ellipse"));

        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 3);
        QCOMPARE(query.value(1).toString(), QString("triangle"));

        QVERIFY(!query.next());
    }
}

void TestDBmanager::database_returnsWrapperForCurrentConnection()
{
    DBmanager manager;

    QVERIFY(manager.createConnection());

    const QSqlDatabase db = manager.database();
    QVERIFY(db.isValid());
    QVERIFY(db.isOpen());

    QCOMPARE(db.connectionName(), QString::fromLatin1(kConnectionName));
    QCOMPARE(db.databaseName(), databaseFilePath());
}

void TestDBmanager::destructor_removesConnectionFromQtRegistry()
{
    QString connectionName;

    {
        DBmanager manager;
        QVERIFY(manager.createConnection());

        connectionName = manager.database().connectionName();
        QVERIFY(QSqlDatabase::contains(connectionName));
    }

    QVERIFY(!QSqlDatabase::contains(connectionName));
}

QTEST_GUILESS_MAIN(TestDBmanager)
#include "test_dbmanager.moc"
