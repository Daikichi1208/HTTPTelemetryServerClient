#include "jsonframer.h"

#include <QJsonDocument>
#include <QJsonParseError>

QByteArray JsonFramer::Encode(const QJsonObject& obj) {
    const QByteArray payload = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    const quint32 len = static_cast<quint32>(payload.size());

    QByteArray out;
    out.resize(4);
    out[0] = static_cast<char>((len >> 24) & 0xFF);
    out[1] = static_cast<char>((len >> 16) & 0xFF);
    out[2] = static_cast<char>((len >> 8) & 0xFF);
    out[3] = static_cast<char>(len & 0xFF);
    out.append(payload);
    return out;
}

QList<QJsonObject> JsonFramer::Decode(QByteArray* buffer, bool* ok) {
    *ok = true;
    QList<QJsonObject> out;

    while (true) {
        if (buffer->size() < 4) return out;

        const quint32 len =
            (static_cast<quint8>((*buffer)[0]) << 24 ) |
            (static_cast<quint8>((*buffer)[1]) << 16) |
            (static_cast<quint8>((*buffer)[2]) << 8) |
            (static_cast<quint8>((*buffer)[3]));

        constexpr quint32 kMaxFrameSize = 4 * 1024 * 1024;
        if(len == 0 || len > kMaxFrameSize) {
            *ok = false;
            return out;
        }

        if (buffer->size() < 4 + static_cast<int>(len)) return out;
        const QByteArray payload = buffer->mid(4, static_cast<int>(len));
        buffer->remove(0, 4 + static_cast<int>(len));

        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
        if(err.error != QJsonParseError::NoError || !doc.isObject()) {
            *ok = false;
            continue;
        }

        out.push_back(doc.object());
    }
}
