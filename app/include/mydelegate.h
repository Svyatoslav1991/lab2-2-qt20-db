#pragma once

#include <QSqlRelationalDelegate>

class MyDelegate : public QSqlRelationalDelegate
{
    Q_OBJECT

public:
    explicit MyDelegate(QObject* parent = nullptr);

    QWidget* createEditor(QWidget* parent,
                          const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override;

    void setEditorData(QWidget* editor,
                       const QModelIndex& index) const override;

    void setModelData(QWidget* editor,
                      QAbstractItemModel* model,
                      const QModelIndex& index) const override;

    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

private:
    static QString penStyleToString(int style);
    static bool isColorColumn(const QModelIndex& index);
    static bool isPenStyleColumn(const QModelIndex& index);
};
