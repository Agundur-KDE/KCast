// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>
#include <cstring>

namespace CastLink {
constexpr quint32 MaxMessage = 1024 * 1024;

inline QString hostName()
{
    return QStringLiteral("de.agundur." CASTLINK_APP);
}

inline QString socketName()
{
    const auto user = QCryptographicHash::hash(QDir::homePath().toUtf8(), QCryptographicHash::Sha256).toHex().left(16);
    return hostName() + QStringLiteral(".castlink.") + QString::fromLatin1(user);
}

inline QJsonObject response(bool ok, const QString &error = {})
{
    QJsonObject object{{QStringLiteral("version"), 1}, {QStringLiteral("ok"), ok}};
    if (!ok)
        object.insert(QStringLiteral("error"), error);
    return object;
}

inline QByteArray frame(const QJsonObject &object)
{
    const auto json = QJsonDocument(object).toJson(QJsonDocument::Compact);
    const auto size = quint32(json.size());
    QByteArray result(reinterpret_cast<const char *>(&size), sizeof(size));
    result.append(json);
    return result;
}

inline quint32 frameSize(const QByteArray &header)
{
    quint32 size = 0;
    if (header.size() >= qsizetype(sizeof(size)))
        std::memcpy(&size, header.constData(), sizeof(size));
    return size;
}

inline QJsonObject parse(const QByteArray &json)
{
    return QJsonDocument::fromJson(json).object();
}

inline QString streamUrl(const QJsonObject &request)
{
    if (request.value(QStringLiteral("version")).toDouble() != 1 ||
        request.value(QStringLiteral("action")).toString() != QStringLiteral("cast"))
        return {};
    const auto text = request.value(QStringLiteral("url")).toString();
    static const QRegularExpression whitespace(QStringLiteral("[\\x00-\\x20\\x7f]"));
    if (text.isEmpty() || text.contains(whitespace))
        return {};
    const QUrl url(text, QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty() || url.authority().contains(QLatin1Char('@')) ||
        (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https")))
        return {};
    return text;
}
}
