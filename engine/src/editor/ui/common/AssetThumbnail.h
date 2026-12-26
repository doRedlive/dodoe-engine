// do@Redlive
#pragma once

#include "dopch.h"

#include "core/application/AssetController.h"
#include "ui/common/QtStringInterop.h"

#include <QByteArray>
#include <QImage>

namespace cakery {

inline QImage QueryAssetThumbnailImage(const AssetController& assets, const QString& path, int size)
{
    Json thumbnail;
    if (!assets.queryThumbnail(ToDodoeString(path), size, thumbnail) || !thumbnail.is_object()) {
        return {};
    }
    if (!thumbnail.contains("data") || !thumbnail["data"].is_string()) {
        return {};
    }
    const std::string encoded = thumbnail["data"].get<std::string>();
    const QByteArray bytes = QByteArray::fromBase64(
        QByteArray(encoded.data(), static_cast<int>(encoded.size())));
    QImage image;
    if (!image.loadFromData(bytes)) {
        return {};
    }
    return image;
}

} // namespace cakery
