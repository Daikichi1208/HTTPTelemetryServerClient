#ifndef JSONFRAMER_H
#define JSONFRAMER_H
#include <QByteArray>
#include <QJsonObject>

class JsonFramer
{
public:
    static QByteArray Encode(const QJsonObject& obj);
    static QList<QJsonObject> Decode(QByteArray* buffer, bool* ok);
};

#endif // JSONFRAMER_H
