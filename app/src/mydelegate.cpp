#include "mydelegate.h"

#include <QApplication>
#include <QColorDialog>
#include <QComboBox>
#include <QPainter>
#include <QPen>
#include <QSqlRelationalTableModel>
#include <QStyle>
#include <QStyleOptionComboBox>
#include <QStyleOptionViewItem>

/**
 * @file mydelegate.cpp
 * @brief Реализация пользовательского делегата MyDelegate.
 */

namespace
{
/**
 * @brief Номер колонки `pencolor` в модели таблицы `figure`.
 *
 * @details
 * Используется делегатом для определения, нужно ли применять
 * пользовательское редактирование и пользовательскую отрисовку цвета.
 */
constexpr int kFigureColorColumn = 2;

/**
 * @brief Номер колонки `penstyle` в модели таблицы `figure`.
 *
 * @details
 * Используется делегатом для определения, нужно ли применять
 * пользовательское редактирование и пользовательскую отрисовку
 * строкового имени стиля пера.
 */
constexpr int kFigurePenStyleColumn = 3;
}

MyDelegate::MyDelegate(QObject* parent)
    : QSqlRelationalDelegate(parent)
{
}

QWidget* MyDelegate::createEditor(QWidget* parent,
                                  const QStyleOptionViewItem& option,
                                  const QModelIndex& index) const
{
    Q_UNUSED(option)

    if (isColorColumn(index)) {
        auto* dialog = new QColorDialog(parent);
        dialog->setOption(QColorDialog::ShowAlphaChannel, false);
        dialog->setOption(QColorDialog::DontUseNativeDialog, true);

        auto* delegate = const_cast<MyDelegate*>(this);
        QObject::connect(dialog, &QColorDialog::colorSelected,
                         dialog,
                         [delegate, dialog](const QColor&) {
                             emit delegate->commitData(dialog);
                             emit delegate->closeEditor(dialog);
                         });

        QObject::connect(dialog, &QColorDialog::rejected,
                         dialog,
                         [delegate, dialog]() {
                             emit delegate->closeEditor(dialog);
                         });

        return dialog;
    }

    if (isPenStyleColumn(index)) {
        auto* combo = new QComboBox(parent);
        combo->addItem(penStyleToString(Qt::SolidLine), static_cast<int>(Qt::SolidLine));
        combo->addItem(penStyleToString(Qt::DashLine), static_cast<int>(Qt::DashLine));
        combo->addItem(penStyleToString(Qt::DotLine), static_cast<int>(Qt::DotLine));
        combo->addItem(penStyleToString(Qt::DashDotLine), static_cast<int>(Qt::DashDotLine));
        combo->addItem(penStyleToString(Qt::DashDotDotLine), static_cast<int>(Qt::DashDotDotLine));
        combo->addItem(penStyleToString(Qt::NoPen), static_cast<int>(Qt::NoPen));
        return combo;
    }

    return QSqlRelationalDelegate::createEditor(parent, option, index);
}

void MyDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    if (isColorColumn(index)) {
        auto* dialog = qobject_cast<QColorDialog*>(editor);
        if (dialog == nullptr) {
            return;
        }

        const QString colorText = index.model()->data(index, Qt::EditRole).toString();
        const QColor color(colorText);

        if (color.isValid()) {
            dialog->setCurrentColor(color);
        } else {
            dialog->setCurrentColor(Qt::black);
        }

        dialog->open();
        return;
    }

    if (isPenStyleColumn(index)) {
        auto* combo = qobject_cast<QComboBox*>(editor);
        if (combo == nullptr) {
            return;
        }

        const int style = index.model()->data(index, Qt::EditRole).toInt();
        const int foundIndex = combo->findData(style);

        if (foundIndex >= 0) {
            combo->setCurrentIndex(foundIndex);
        }
        return;
    }

    QSqlRelationalDelegate::setEditorData(editor, index);
}

void MyDelegate::setModelData(QWidget* editor,
                              QAbstractItemModel* model,
                              const QModelIndex& index) const
{
    if (isColorColumn(index)) {
        auto* dialog = qobject_cast<QColorDialog*>(editor);
        if (dialog == nullptr) {
            return;
        }

        const QColor color = dialog->currentColor();
        if (color.isValid()) {
            model->setData(index, color.name(), Qt::EditRole);
        }
        return;
    }

    if (isPenStyleColumn(index)) {
        auto* combo = qobject_cast<QComboBox*>(editor);
        if (combo == nullptr) {
            return;
        }

        model->setData(index, combo->currentData(), Qt::EditRole);
        return;
    }

    QSqlRelationalDelegate::setModelData(editor, model, index);
}

void MyDelegate::paint(QPainter* painter,
                       const QStyleOptionViewItem& option,
                       const QModelIndex& index) const
{
    if (isColorColumn(index)) {
        const QString colorText = index.model()->data(index, Qt::DisplayRole).toString();

        painter->save();

        drawBackground(painter, option, index);

        QRect rect = option.rect.adjusted(4, 4, -4, -4);
        QRect colorRect = rect;
        colorRect.setWidth(24);

        painter->setPen(Qt::black);
        painter->setBrush(QColor(colorText));
        painter->drawRect(colorRect);

        QRect textRect = rect.adjusted(32, 0, 0, 0);
        drawDisplay(painter, option, textRect, colorText);
        drawFocus(painter, option, option.rect);

        painter->restore();
        return;
    }

    if (isPenStyleColumn(index)) {
        const int style = index.model()->data(index, Qt::EditRole).toInt();
        const QString text = penStyleToString(style);

        QStyleOptionComboBox comboOption;
        comboOption.rect = option.rect;
        comboOption.currentText = text;
        comboOption.state = option.state;

        QApplication::style()->drawComplexControl(QStyle::CC_ComboBox,
                                                  &comboOption,
                                                  painter);
        QApplication::style()->drawItemText(painter,
                                            comboOption.rect,
                                            Qt::AlignCenter,
                                            QApplication::palette(),
                                            true,
                                            text);
        return;
    }

    QSqlRelationalDelegate::paint(painter, option, index);
}

QString MyDelegate::penStyleToString(int style)
{
    switch (style) {
    case Qt::SolidLine:
        return "SolidLine";
    case Qt::DashLine:
        return "DashLine";
    case Qt::DotLine:
        return "DotLine";
    case Qt::DashDotLine:
        return "DashDotLine";
    case Qt::DashDotDotLine:
        return "DashDotDotLine";
    case Qt::NoPen:
        return "NoPen";
    default:
        return "Unknown";
    }
}

bool MyDelegate::isColorColumn(const QModelIndex& index)
{
    return index.column() == kFigureColorColumn;
}

bool MyDelegate::isPenStyleColumn(const QModelIndex& index)
{
    return index.column() == kFigurePenStyleColumn;
}
