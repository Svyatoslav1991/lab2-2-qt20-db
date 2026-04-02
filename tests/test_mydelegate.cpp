/**
 * @file test_mydelegate.cpp
 * @brief Юнит-тесты для пользовательского делегата MyDelegate.
 *
 * @details
 * Данный набор тестов проверяет корректность работы класса `MyDelegate`,
 * который специализирует поведение `QSqlRelationalDelegate` для колонок
 * `pencolor` и `penstyle`.
 *
 * Покрываются следующие сценарии:
 * - создание корректного редактора для цветовой колонки;
 * - создание корректного редактора для колонки стиля пера;
 * - использование базового редактора для остальных колонок;
 * - генерация сигналов `commitData` и `closeEditor` при выборе цвета;
 * - корректная обработка отмены выбора цвета;
 * - заполнение редактора данными модели;
 * - сохранение изменённых данных из редактора обратно в модель;
 * - пользовательская отрисовка ячейки цвета;
 * - пользовательская отрисовка ячейки стиля пера.
 *
 * В качестве модели в тестах используется `QStandardItemModel`, поскольку
 * логика делегата в проверяемых сценариях зависит только от индекса колонки
 * и значения данных, а не от конкретной SQL-реализации модели.
 */

#include <QtTest/QtTest>

#include <QAbstractItemDelegate>
#include <QColorDialog>
#include <QComboBox>
#include <QImage>
#include <QLineEdit>
#include <QPainter>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>
#include <QWidget>

#include "mydelegate.h"

/**
 * @brief Набор юнит-тестов для класса MyDelegate.
 *
 * @details
 * Тестовый класс проверяет как редакторскую, так и отрисовочную логику
 * пользовательского делегата:
 * - метод `createEditor()`;
 * - метод `setEditorData()`;
 * - метод `setModelData()`;
 * - метод `paint()`;
 * - сигнальное поведение `QColorDialog`, создаваемого делегатом.
 *
 * Тесты построены так, чтобы проверять наблюдаемое поведение через публичный
 * интерфейс делегата без обращения к его приватной реализации.
 */
class TestMyDelegate : public QObject
{
    Q_OBJECT

private slots:
    /**
     * @brief Выполняет общую инициализацию перед запуском тестов.
     *
     * @details
     * Регистрирует метатипы, которые используются в сигналах Qt и
     * анализируются через `QSignalSpy`.
     */
    void initTestCase();

    /**
     * @brief Проверяет, что для колонки цвета создаётся `QColorDialog`.
     *
     * @details
     * Дополнительно проверяются опции созданного диалога:
     * - отключён альфа-канал;
     * - используется не нативный диалог.
     */
    void createEditor_colorColumn_returnsColorDialog();

    /**
     * @brief Проверяет, что для колонки стиля пера создаётся `QComboBox`.
     *
     * @details
     * Также проверяется, что комбобокс:
     * - содержит ожидаемое количество элементов;
     * - содержит правильные строковые имена стилей;
     * - хранит корректные числовые значения `Qt::PenStyle` в `userData`.
     */
    void createEditor_penStyleColumn_returnsComboBoxWithExpectedItems();

    /**
     * @brief Проверяет, что для обычной колонки создаётся базовый редактор.
     *
     * @details
     * Для текстовых данных ожидается стандартный редактор `QLineEdit`,
     * создаваемый базовой реализацией делегата.
     */
    void createEditor_otherColumn_returnsDefaultEditor();

    /**
     * @brief Проверяет, что выбор цвета приводит к `commitData` и `closeEditor`.
     *
     * @details
     * Тест эмулирует испускание сигнала `colorSelected()` у `QColorDialog`
     * и проверяет, что делегат завершает редактирование корректно:
     * - коммитит данные;
     * - закрывает редактор.
     */
    void colorDialog_colorSelected_emitsCommitAndClose();

    /**
     * @brief Проверяет, что отмена выбора цвета не вызывает `commitData`.
     *
     * @details
     * При отклонении диалога должен быть только закрыт редактор,
     * без записи данных в модель.
     */
    void colorDialog_rejected_emitsOnlyClose();

    /**
     * @brief Проверяет установку валидного цвета из модели в `QColorDialog`.
     *
     * @details
     * Если в модели хранится корректная строка цвета в формате `#RRGGBB`,
     * делегат должен установить этот цвет как текущий в редакторе.
     */
    void setEditorData_colorColumn_validColor_setsCurrentColor();

    /**
     * @brief Проверяет fallback на чёрный цвет при невалидной строке цвета.
     *
     * @details
     * Если строковое значение цвета в модели не распознаётся как `QColor`,
     * делегат должен использовать безопасное значение по умолчанию — `Qt::black`.
     */
    void setEditorData_colorColumn_invalidColor_fallsBackToBlack();

    /**
     * @brief Проверяет выбор корректного элемента `QComboBox` по значению модели.
     *
     * @details
     * Если в модели хранится числовое значение стиля пера, делегат должен
     * выбрать в комбобоксе соответствующий элемент.
     */
    void setEditorData_penStyleColumn_selectsMatchingItem();

    /**
     * @brief Проверяет запись выбранного цвета из редактора в модель.
     *
     * @details
     * Делегат должен сохранить цвет как строку формата `#RRGGBB`
     * через `Qt::EditRole`.
     */
    void setModelData_colorColumn_writesHexColorNameToModel();

    /**
     * @brief Проверяет запись выбранного стиля пера из `QComboBox` в модель.
     *
     * @details
     * В модель должно быть записано числовое значение `Qt::PenStyle`,
     * связанное с текущим элементом комбобокса.
     */
    void setModelData_penStyleColumn_writesSelectedStyleToModel();

    /**
     * @brief Проверяет пользовательскую отрисовку цветовой ячейки.
     *
     * @details
     * Отрисовка должна содержать закрашенный прямоугольник цветом,
     * хранящимся в модели. Тест проверяет это по цвету пикселя
     * в ожидаемой области изображения.
     */
    void paint_colorColumn_drawsColorSwatch();

    /**
     * @brief Проверяет, что отрисовка ячейки стиля пера действительно происходит.
     *
     * @details
     * Тест не сравнивает изображение попиксельно с эталоном, а использует
     * более устойчивую проверку: после отрисовки на белом фоне должен
     * появиться хотя бы один пиксель, отличный от белого.
     */
    void paint_penStyleColumn_drawsSomething();
};

/**
 * @brief Регистрирует метатипы, используемые в тестах сигналов Qt.
 */
void TestMyDelegate::initTestCase()
{
    qRegisterMetaType<QWidget*>("QWidget*");
    qRegisterMetaType<QAbstractItemDelegate::EndEditHint>(
        "QAbstractItemDelegate::EndEditHint");
}

/**
 * @brief Проверяет создание `QColorDialog` для колонки `pencolor`.
 */
void TestMyDelegate::createEditor_colorColumn_returnsColorDialog()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);
    const QStyleOptionViewItem option;

    QWidget* editor = delegate.createEditor(&parent, option, index);
    QVERIFY(editor != nullptr);

    auto* dialog = qobject_cast<QColorDialog*>(editor);
    QVERIFY(dialog != nullptr);

    QVERIFY(!dialog->testOption(QColorDialog::ShowAlphaChannel));
    QVERIFY(dialog->testOption(QColorDialog::DontUseNativeDialog));
}

/**
 * @brief Проверяет создание и состав элементов `QComboBox` для `penstyle`.
 */
void TestMyDelegate::createEditor_penStyleColumn_returnsComboBoxWithExpectedItems()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 3);
    const QStyleOptionViewItem option;

    QWidget* editor = delegate.createEditor(&parent, option, index);
    QVERIFY(editor != nullptr);

    auto* combo = qobject_cast<QComboBox*>(editor);
    QVERIFY(combo != nullptr);

    QCOMPARE(combo->count(), 6);

    QCOMPARE(combo->itemText(0), QString("SolidLine"));
    QCOMPARE(combo->itemData(0).toInt(), static_cast<int>(Qt::SolidLine));

    QCOMPARE(combo->itemText(1), QString("DashLine"));
    QCOMPARE(combo->itemData(1).toInt(), static_cast<int>(Qt::DashLine));

    QCOMPARE(combo->itemText(2), QString("DotLine"));
    QCOMPARE(combo->itemData(2).toInt(), static_cast<int>(Qt::DotLine));

    QCOMPARE(combo->itemText(3), QString("DashDotLine"));
    QCOMPARE(combo->itemData(3).toInt(), static_cast<int>(Qt::DashDotLine));

    QCOMPARE(combo->itemText(4), QString("DashDotDotLine"));
    QCOMPARE(combo->itemData(4).toInt(), static_cast<int>(Qt::DashDotDotLine));

    QCOMPARE(combo->itemText(5), QString("NoPen"));
    QCOMPARE(combo->itemData(5).toInt(), static_cast<int>(Qt::NoPen));
}

/**
 * @brief Проверяет использование стандартного редактора для обычной колонки.
 */
void TestMyDelegate::createEditor_otherColumn_returnsDefaultEditor()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);
    model.setData(model.index(0, 0), QString("abc"), Qt::EditRole);

    const QModelIndex index = model.index(0, 0);
    const QStyleOptionViewItem option;

    QWidget* editor = delegate.createEditor(&parent, option, index);
    QVERIFY(editor != nullptr);

    /// Для обычных текстовых данных базовый делегат обычно создаёт `QLineEdit`.
    QVERIFY(qobject_cast<QLineEdit*>(editor) != nullptr);
}

/**
 * @brief Проверяет сигнальное поведение при подтверждении выбора цвета.
 */
void TestMyDelegate::colorDialog_colorSelected_emitsCommitAndClose()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);
    const QStyleOptionViewItem option;

    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* dialog = qobject_cast<QColorDialog*>(editor);
    QVERIFY(dialog != nullptr);

    QSignalSpy commitSpy(&delegate, SIGNAL(commitData(QWidget*)));
    QSignalSpy closeSpy(&delegate, SIGNAL(closeEditor(QWidget*,QAbstractItemDelegate::EndEditHint)));

    const QColor chosenColor("#123456");

    const bool invoked = QMetaObject::invokeMethod(
        dialog,
        "colorSelected",
        Qt::DirectConnection,
        Q_ARG(QColor, chosenColor));

    QVERIFY(invoked);
    QCOMPARE(commitSpy.count(), 1);
    QCOMPARE(closeSpy.count(), 1);
}

/**
 * @brief Проверяет сигнальное поведение при отмене выбора цвета.
 */
void TestMyDelegate::colorDialog_rejected_emitsOnlyClose()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);
    const QStyleOptionViewItem option;

    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* dialog = qobject_cast<QColorDialog*>(editor);
    QVERIFY(dialog != nullptr);

    QSignalSpy commitSpy(&delegate, SIGNAL(commitData(QWidget*)));
    QSignalSpy closeSpy(&delegate, SIGNAL(closeEditor(QWidget*,QAbstractItemDelegate::EndEditHint)));

    const bool invoked = QMetaObject::invokeMethod(
        dialog,
        "rejected",
        Qt::DirectConnection);

    QVERIFY(invoked);
    QCOMPARE(commitSpy.count(), 0);
    QCOMPARE(closeSpy.count(), 1);
}

/**
 * @brief Проверяет загрузку корректного цвета из модели в редактор.
 */
void TestMyDelegate::setEditorData_colorColumn_validColor_setsCurrentColor()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);
    model.setData(index, QString("#336699"), Qt::EditRole);

    const QStyleOptionViewItem option;
    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* dialog = qobject_cast<QColorDialog*>(editor);
    QVERIFY(dialog != nullptr);

    delegate.setEditorData(dialog, index);

    QCOMPARE(dialog->currentColor(), QColor("#336699"));
    dialog->close();
}

/**
 * @brief Проверяет установку цвета по умолчанию при невалидном значении.
 */
void TestMyDelegate::setEditorData_colorColumn_invalidColor_fallsBackToBlack()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);
    model.setData(index, QString("not_a_color"), Qt::EditRole);

    const QStyleOptionViewItem option;
    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* dialog = qobject_cast<QColorDialog*>(editor);
    QVERIFY(dialog != nullptr);

    delegate.setEditorData(dialog, index);

    QCOMPARE(dialog->currentColor(), QColor(Qt::black));
    dialog->close();
}

/**
 * @brief Проверяет выбор корректного стиля пера в `QComboBox`.
 */
void TestMyDelegate::setEditorData_penStyleColumn_selectsMatchingItem()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 3);
    model.setData(index, static_cast<int>(Qt::DashDotLine), Qt::EditRole);

    const QStyleOptionViewItem option;
    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* combo = qobject_cast<QComboBox*>(editor);
    QVERIFY(combo != nullptr);

    combo->setCurrentIndex(0);
    delegate.setEditorData(combo, index);

    QCOMPARE(combo->currentData().toInt(), static_cast<int>(Qt::DashDotLine));
    QCOMPARE(combo->currentText(), QString("DashDotLine"));
}

/**
 * @brief Проверяет запись выбранного цвета обратно в модель.
 */
void TestMyDelegate::setModelData_colorColumn_writesHexColorNameToModel()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);

    const QStyleOptionViewItem option;
    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* dialog = qobject_cast<QColorDialog*>(editor);
    QVERIFY(dialog != nullptr);

    dialog->setCurrentColor(QColor("#abcdef"));
    delegate.setModelData(dialog, &model, index);

    QCOMPARE(model.data(index, Qt::EditRole).toString(), QString("#abcdef"));
}

/**
 * @brief Проверяет запись выбранного стиля пера обратно в модель.
 */
void TestMyDelegate::setModelData_penStyleColumn_writesSelectedStyleToModel()
{
    MyDelegate delegate;
    QWidget parent;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 3);

    const QStyleOptionViewItem option;
    QWidget* editor = delegate.createEditor(&parent, option, index);
    auto* combo = qobject_cast<QComboBox*>(editor);
    QVERIFY(combo != nullptr);

    const int comboIndex = combo->findData(static_cast<int>(Qt::DashDotDotLine));
    QVERIFY(comboIndex >= 0);

    combo->setCurrentIndex(comboIndex);
    delegate.setModelData(combo, &model, index);

    QCOMPARE(model.data(index, Qt::EditRole).toInt(),
             static_cast<int>(Qt::DashDotDotLine));
}

/**
 * @brief Проверяет, что цветовая ячейка рисуется с ожидаемым цветом.
 *
 * @details
 * Тест использует offscreen-отрисовку в `QImage` и проверяет цвет пикселя
 * внутри области цветового прямоугольника.
 */
void TestMyDelegate::paint_colorColumn_drawsColorSwatch()
{
    MyDelegate delegate;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 2);
    model.setData(index, QString("#112233"), Qt::DisplayRole);

    QImage image(120, 40, QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    QStyleOptionViewItem option;
    option.rect = QRect(0, 0, 100, 30);

    delegate.paint(&painter, option, index);
    painter.end();

    const QColor sampled = image.pixelColor(12, 15);
    QCOMPARE(sampled, QColor("#112233"));
}

/**
 * @brief Проверяет наличие хотя бы одного изменённого пикселя после отрисовки.
 *
 * @param image Изображение, которое нужно проверить.
 * @retval true  На изображении найден хотя бы один пиксель, отличный от белого.
 * @retval false Все пиксели изображения остались белыми.
 */
static bool hasNonWhitePixel(const QImage& image)
{
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y) != QColor(Qt::white)) {
                return true;
            }
        }
    }
    return false;
}

/**
 * @brief Проверяет, что отрисовка ячейки стиля пера действительно выполняется.
 */
void TestMyDelegate::paint_penStyleColumn_drawsSomething()
{
    MyDelegate delegate;
    QStandardItemModel model(1, 5);

    const QModelIndex index = model.index(0, 3);
    model.setData(index, static_cast<int>(Qt::DashLine), Qt::EditRole);

    QImage image(160, 40, QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    QStyleOptionViewItem option;
    option.rect = QRect(0, 0, 140, 30);

    delegate.paint(&painter, option, index);
    painter.end();

    QVERIFY(hasNonWhitePixel(image));
}

QTEST_MAIN(TestMyDelegate)
#include "test_mydelegate.moc"
