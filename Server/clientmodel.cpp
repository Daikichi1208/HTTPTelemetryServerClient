#include "clientmodel.h"

ClientModel::ClientModel(QObject* parent)
    : QAbstractTableModel(parent) {}

int ClientModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return items_.size();
}

int ClientModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return 3;
}

QVariant ClientModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole)
        return {};

    const Item& item = items_[index.row()];

    switch (index.column()) {
    case 0: return item.client_id;
    case 1: return item.ip;
    case 2: return item.status;
    }

    return {};
}

QVariant ClientModel::headerData(int section,
                                 Qt::Orientation orientation,
                                 int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return {};

    switch (section) {
    case 0: return "Client ID";
    case 1: return "IP";
    case 2: return "Status";
    }

    return {};
}

int ClientModel::findRow(const QString& client_id) const {
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].client_id == client_id)
            return i;
    }
    return -1;
}

void ClientModel::clientUp(const QString& client_id, const QString& ip) {
    int row = findRow(client_id);

    if (row >= 0) {
        items_[row].ip = ip;
        items_[row].status = "Connected";

        emit dataChanged(index(row, 0), index(row, 2));
        return;
    }

    beginInsertRows({}, items_.size(), items_.size());
    items_.push_back({client_id, ip, "Connected"});
    endInsertRows();

    emit clientsCountChanged();
}

void ClientModel::clientDown(const QString& client_id) {
    int row = findRow(client_id);
    if (row < 0)
        return;

    items_[row].status = "Disconnected";
    emit dataChanged(index(row, 0), index(row, 2));
}

void ClientModel::clear() {
    beginResetModel();
    items_.clear();
    endResetModel();
}
