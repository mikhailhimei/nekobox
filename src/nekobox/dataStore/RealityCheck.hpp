#pragma once

#include <nekobox/dataStore/HTTPRequestHelper.hpp>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>
#include <functional>
#include <string_view>

namespace RealityCheck {

inline QString userId(const QString &name) {
    static const QRegularExpression reality(QStringLiteral("^VLESS-Reality-([a-zA-Z0-9]+)$"));
    static const QRegularExpression legacy(QStringLiteral("(?:^|-)([PT][0-9]+)$"));
    const auto trimmed = name.trimmed();
    const auto match = reality.match(trimmed);
    return match.hasMatch() ? match.captured(1) : legacy.match(trimmed).captured(1);
}

inline QUrl parseServer(const QString &value) {
    const QUrl url(value.trimmed(), QUrl::StrictMode);
    if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https") ||
        url.host().isEmpty() || !url.userInfo().isEmpty() || url.hasQuery() ||
        url.hasFragment() || (!url.path().isEmpty() && url.path() != "/")) {
        return {};
    }
    return url;
}

inline QUrl endpoint(const QString &server) {
    auto url = parseServer(server);
    if (url.isEmpty()) url = QUrl(QStringLiteral("http://lamaamaama.hopto.org:8000"));
    url.setPath(QStringLiteral("/check-user/vless"));
    return url;
}

inline QString discover(const QString &host) {
    QUrl url;
    url.setScheme("http");
    url.setHost(host);
    url.setPort(8000);
    url.setPath("/check-url");
    if (!url.isValid() || url.host().isEmpty()) return {};

    cpr::Session request;
    request.SetUrl(cpr::Url{url.toEncoded().toStdString()});
    request.SetTimeout(cpr::Timeout{5000});
    request.SetRedirect(cpr::Redirect{false});
    request.SetProxies({{"http", ""}, {"https", ""}});
    QByteArray body;
    bool tooLarge = false;
    std::function<bool(std::string_view, intptr_t)> receive = [&](std::string_view chunk, intptr_t) {
        if (chunk.size() > static_cast<size_t>(4096 - body.size())) {
            tooLarge = true;
            return false;
        }
        body.append(chunk.data(), static_cast<qsizetype>(chunk.size()));
        return true;
    };
    request.SetWriteCallback(receive);
    const auto response = request.Get();
    if (tooLarge || response.error || response.status_code < 200 || response.status_code >= 300) return {};
    return parseServer(QJsonDocument::fromJson(body).object().value("url").toString()).toString();
}

} // namespace RealityCheck
