#ifndef CLIENTMODEL_H
#define CLIENTMODEL_H

#include <QAbstractTableModel>
#include <QVector>
#include <QString>

class ClientModel : public QAbstractTableModel
{
    Q_OBJECT
    Q_PROPERTY(int clientsCount READ clientsCount NOTIFY clientsCountChanged FINAL)

public:
    explicit ClientModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    int clientsCount() const { return rowCount(); }

signals:
    void clientsCountChanged();

public slots:
    void clientUp(const QString& client_id, const QString& ip);
    void clientDown(const QString& client_id);
    void clear();

private:
    struct Item {
        QString client_id;
        QString ip;
        QString status;
    };

    QVector<Item> items_;

    int findRow(const QString& client_id) const;
};

#endif // CLIENTMODEL_H
