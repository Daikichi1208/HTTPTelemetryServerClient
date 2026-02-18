#include "datamodel.h"

DataModel::DataModel(QObject *parent)
    : QAbstractTableModel{parent}
{}

int DataModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return items_.size();
}

int DataModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid())
        return 0;
    return 4;
}

QVariant DataModel::data(const QModelIndex& index, int role) const {
    if(!index.isValid() || role != Qt::DisplayRole)
        return {};

    const Item& item = items_[index.row()];

    switch (index.column()) {
        case 0: return item.client_id;
        case 1: return item.type;
        case 2: return item.content;
        case 3: return item.time_iso;
        default: return {};
    }
}

QVariant DataModel::headerData(int section,
                               Qt::Orientation orientation,
                               int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return {};

    switch (section) {
        case 0: return "Client";
        case 1: return "Type";
        case 2: return "Content";
        case 3: return "Time";
        default: return {};
    }
}

/*int DataModel::rowCount() const {
    return QAbstractTableModel::rowCount({});
}*/

void DataModel::clear() {
    beginResetModel();
    items_.clear();
    endResetModel();
}

void DataModel::setMaxRows(int max_rows) {
    if (max_rows <= 0)
        return;

    max_rows_ = max_rows;
    trimToLimit();
}


int DataModel::maxRows() const {
    return max_rows_;
}

void DataModel::appendRow(const QString& client_id,
                          const QString& type,
                          const QString& content,
                          const QString& time_iso) {
    const int newRow = items_.size();
    beginInsertRows({}, newRow, newRow);
    items_.push_back({client_id, type, content, time_iso});
    endInsertRows();

    trimToLimit();
}

void DataModel::trimToLimit() {
    if(max_rows_ <= 0)
        return;

    const int extra = items_.size() - max_rows_;
    if (extra <= 0)
        return;

    beginRemoveRows({}, 0, extra - 1);
    items_.erase(items_.begin(), items_.begin() + extra);
    endRemoveRows();
}
