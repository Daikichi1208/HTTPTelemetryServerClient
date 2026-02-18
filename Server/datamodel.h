#ifndef DATAMODEL_H
#define DATAMODEL_H

#include <QAbstractTableModel>

class DataModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit DataModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation, int role) const override;

    //Q_INVOKABLE int rowCount() const;

    Q_INVOKABLE void clear();
    Q_INVOKABLE void setMaxRows(int max_rows);
    Q_INVOKABLE int maxRows() const;

public slots:
    void appendRow(const QString& client_id,
                   const QString& type,
                   const QString& content,
                   const QString& time_iso);
private:
    struct Item {
        QString client_id;
        QString type;
        QString content;
        QString time_iso;
    };

    void trimToLimit();

    QVector<Item> items_;
    int max_rows_ = 2000;
};

#endif // DATAMODEL_H
