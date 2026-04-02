#pragma once

#include <QSqlRelationalDelegate>

/**
 * @file mydelegate.h
 * @brief Объявление пользовательского делегата MyDelegate для отображения
 *        и редактирования полей `pencolor` и `penstyle`.
 *
 * @details
 * Класс `MyDelegate` расширяет стандартный `QSqlRelationalDelegate` и
 * добавляет специализированное поведение для двух колонок подчинённой
 * таблицы `figure`:
 * - колонка `pencolor` редактируется через `QColorDialog` и отображается
 *   как цветной прямоугольник с текстовым представлением цвета;
 * - колонка `penstyle` редактируется через `QComboBox` и отображается
 *   как строковое имя стиля пера вместо числового значения.
 *
 * Наследование от `QSqlRelationalDelegate` выбрано для того, чтобы
 * не потерять стандартную поддержку реляционных полей, в частности
 * отображение и редактирование внешнего ключа `id_type` в
 * `QSqlRelationalTableModel`.
 *
 * @note
 * Делегат рассчитан на текущую структуру таблицы `figure`, где:
 * - `pencolor` находится в колонке 2;
 * - `penstyle` находится в колонке 3.
 *
 * Если порядок колонок модели изменится, потребуется скорректировать
 * внутренние проверки `isColorColumn()` и `isPenStyleColumn()`.
 */
class MyDelegate : public QSqlRelationalDelegate
{
    Q_OBJECT

public:
    /**
     * @brief Конструирует делегат редактирования и отображения ячеек.
     * @param parent Родительский объект Qt.
     */
    explicit MyDelegate(QObject* parent = nullptr);

    /**
     * @brief Создаёт редактор для заданной ячейки модели.
     *
     * @details
     * Поведение зависит от номера колонки:
     * - для `pencolor` создаётся `QColorDialog`;
     * - для `penstyle` создаётся `QComboBox` со списком допустимых
     *   значений `Qt::PenStyle`;
     * - для всех остальных колонок используется базовая реализация
     *   `QSqlRelationalDelegate`.
     *
     * @param parent Родительский виджет редактора.
     * @param option Параметры отрисовки и редактирования ячейки.
     * @param index  Индекс редактируемой ячейки.
     * @return Указатель на созданный редактор.
     */
    QWidget* createEditor(QWidget* parent,
                          const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;

    /**
     * @brief Инициализирует редактор значением из модели.
     *
     * @details
     * - Для `pencolor` текущий текст цвета преобразуется в `QColor` и
     *   устанавливается в `QColorDialog`.
     * - Для `penstyle` выбирается соответствующий элемент в `QComboBox`
     *   по связанному числовому значению.
     * - Для остальных колонок используется базовая реализация.
     *
     * @param editor Виджет-редактор, ранее созданный методом createEditor().
     * @param index  Индекс редактируемой ячейки.
     */
    void setEditorData(QWidget* editor,
                       const QModelIndex& index) const override;

    /**
     * @brief Сохраняет изменённые данные из редактора обратно в модель.
     *
     * @details
     * - Для `pencolor` в модель записывается строковое представление цвета
     *   в формате `#RRGGBB`.
     * - Для `penstyle` в модель записывается числовое значение,
     *   соответствующее выбранному `Qt::PenStyle`.
     * - Для остальных колонок используется базовая реализация.
     *
     * @param editor Виджет-редактор.
     * @param model  Модель, в которую сохраняются изменения.
     * @param index  Индекс редактируемой ячейки.
     */
    void setModelData(QWidget* editor,
                      QAbstractItemModel* model,
                      const QModelIndex& index) const override;

    /**
     * @brief Отрисовывает содержимое ячейки с учётом пользовательского оформления.
     *
     * @details
     * - Для `pencolor` рисуется цветной прямоугольник и строка цвета.
     * - Для `penstyle` рисуется строковое представление стиля в виде
     *   псевдо-комбобокса.
     * - Для остальных колонок используется базовая отрисовка
     *   `QSqlRelationalDelegate`.
     *
     * @param painter Объект рисования Qt.
     * @param option  Параметры отрисовки ячейки.
     * @param index   Индекс отрисовываемой ячейки.
     */
    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

private:
    /**
     * @brief Преобразует числовое значение стиля пера в строковое имя.
     *
     * @param style Числовое значение, соответствующее `Qt::PenStyle`.
     * @return Строковое представление стиля пера.
     */
    static QString penStyleToString(int style);

    /**
     * @brief Проверяет, соответствует ли индекс колонке `pencolor`.
     * @param index Проверяемый индекс модели.
     * @retval true  Индекс относится к колонке цвета.
     * @retval false Индекс относится к другой колонке.
     */
    static bool isColorColumn(const QModelIndex& index);

    /**
     * @brief Проверяет, соответствует ли индекс колонке `penstyle`.
     * @param index Проверяемый индекс модели.
     * @retval true  Индекс относится к колонке стиля пера.
     * @retval false Индекс относится к другой колонке.
     */
    static bool isPenStyleColumn(const QModelIndex& index);
};
