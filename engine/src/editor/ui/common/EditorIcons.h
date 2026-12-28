// do@Redlive
#pragma once
#include "dopch.h"

#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QIcon>
#include <QHash>
#include <QPixmap>
#include <QSize>
#include <QStringList>

#include "services/EditorResourceLocator.h"
#include "ui/common/QtStringInterop.h"

namespace cakery {

inline QIcon editorIcon(const QString& fileName)
{
    static QHash<QString, QIcon> cache;
    const auto cached = cache.constFind(fileName);
    if (cached != cache.constEnd()) return cached.value();
    QString path;
    if (const EditorResourceLocator* locator = EditorResourceLocator::Active()) {
        const FsPath resolved = locator->resolve(
            String("editor://icons/") + ToDodoeString(fileName));
        if (!resolved.empty()) {
            path = ToQString(resolved.string());
        }
    }
    if (path.isEmpty()) {
        path = QDir(QApplication::applicationDirPath())
            .filePath(QStringLiteral("resources/pictures/Icons/") + fileName);
    }
    const QIcon icon(path);
    cache.insert(fileName, icon);
    return icon;
}

inline QString editorThemeName()
{
    const QVariant theme = QApplication::instance()->property("editorTheme");
    return theme.isValid() && theme.canConvert<QString>()
        ? theme.toString()
        : QStringLiteral("cakery-dark");
}

inline QColor editorIconAccent(const QString& fileName)
{
    // Color the actual SVG pixels: QSS text colors do not tint QIcon artwork.
    if (QStringList{"play.svg", "plus.svg", "code.svg", "map.svg"}.contains(fileName)) return QColor("#50fa7b");
    if (QStringList{"sun.svg", "folder.svg", "audio.svg", "bulb.svg", "particles.svg"}.contains(fileName)) return QColor("#f1fa8c");
    if (QStringList{"square.svg", "rotate-3d.svg", "image.svg", "shapes.svg"}.contains(fileName)) return QColor("#ff79c6");
    if (QStringList{"move-3d.svg", "camera.svg", "sky-light.svg", "step-forward.svg", "scene.svg", "viewport-2d.svg", "viewport-3d.svg", "copy.svg"}.contains(fileName)) return QColor("#8be9fd");
    if (QStringList{"scale-3d.svg", "box.svg", "spot-light.svg", "physics.svg", "undo.svg", "redo.svg"}.contains(fileName)) return QColor("#ffb86c");
    if (QStringList{"grid.svg", "ui-layout.svg", "animation.svg", "pause.svg", "material.svg", "pivot.svg", "center.svg"}.contains(fileName)) return QColor("#bd93f9");
    if (QStringList{"local.svg", "world.svg", "frame.svg"}.contains(fileName)) return QColor("#8be9fd");
    if (fileName == QStringLiteral("magnet.svg")) return QColor("#ffb86c");
    if (fileName == QStringLiteral("pin.svg")) return QColor("#bfbfd2");
    if (fileName == QStringLiteral("pin-auto-hide.svg")) return QColor("#bd93f9");
    if (fileName == QStringLiteral("trash.svg")) return QColor("#ff5555");
    if (QStringList{"refresh-ccw.svg", "prefab.svg", "hand.svg"}.contains(fileName)) return QColor("#91baff");
    if (fileName == QStringLiteral("entity.svg")) return QColor("#bfbfd2");
    return QColor("#f8f8f2");
}

inline QIcon editorThemedIcon(const QString& fileName)
{
    const QString theme = editorThemeName();
    static QHash<QString, QIcon> cache;
    const QString cacheKey = theme + QLatin1Char('/') + fileName;
    const auto cached = cache.constFind(cacheKey);
    if (cached != cache.constEnd()) return cached.value();

    QIcon tinted;
    const QIcon source = editorIcon(fileName);
    QColor accent = editorIconAccent(fileName);
    if (theme == QStringLiteral("cakery-light")) {
        accent = accent == QColor("#f8f8f2") ? QColor("#35465f") : accent.darker(190);
    }
    const QSize iconSizes[] = {QSize(16, 16), QSize(20, 20), QSize(24, 24), QSize(32, 32), QSize(64, 64)};
    for (const QSize& size : iconSizes) {
        const QPixmap sourcePixmap = source.pixmap(size);
        if (sourcePixmap.isNull()) {
            continue;
        }

        QImage image = sourcePixmap.toImage().convertToFormat(QImage::Format_ARGB32);
        QImage muted(image.size(), image.format());
        muted.setDevicePixelRatio(image.devicePixelRatio());
        for (int y = 0; y < image.height(); ++y) {
            auto* row = reinterpret_cast<QRgb*>(image.scanLine(y));
            auto* dim = reinterpret_cast<QRgb*>(muted.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                const int alpha = qAlpha(row[x]);
                row[x] = qRgba(accent.red(), accent.green(), accent.blue(), alpha);
                dim[x] = qRgba(accent.red(), accent.green(), accent.blue(), alpha / 2);
            }
        }
        const auto normal = QPixmap::fromImage(image);
        for (const auto mode : {QIcon::Normal, QIcon::Active, QIcon::Selected}) {
            tinted.addPixmap(normal, mode, QIcon::Off);
            tinted.addPixmap(normal, mode, QIcon::On);
        }
        // Inactive actions retain their hue. Play stays lit while running.
        const auto disabled = QPixmap::fromImage(muted);
        tinted.addPixmap(disabled, QIcon::Disabled, QIcon::Off);
        tinted.addPixmap(fileName == QStringLiteral("play.svg") ? normal : disabled,
                         QIcon::Disabled, QIcon::On);
    }

    if (tinted.isNull()) return source;
    cache.insert(cacheKey, tinted);
    return tinted;
}

inline QIcon editorDockPinIcon()
{
    const QIcon docked = editorThemedIcon(QStringLiteral("pin.svg"));
    const QIcon autoHidden = editorThemedIcon(QStringLiteral("pin-auto-hide.svg"));
    QIcon icon;
    for (const int pixels : {16, 20, 24, 32, 48, 64}) {
        const QSize size(pixels, pixels);
        for (const QIcon::Mode mode : {QIcon::Normal, QIcon::Active, QIcon::Selected, QIcon::Disabled}) {
            icon.addPixmap(docked.pixmap(size, mode), mode, QIcon::Off);
            icon.addPixmap(autoHidden.pixmap(size, mode), mode, QIcon::On);
        }
    }
    return icon;
}

inline QIcon editorAssetIcon(const QString& type, const QString& path, bool directory = false)
{
    if (directory) return editorThemedIcon(QStringLiteral("folder.svg"));
    const QString ext = QFileInfo(path).suffix().toLower();
    if (ext == QStringLiteral("cs") || ext == QStringLiteral("lua") || ext == QStringLiteral("py"))
        return editorThemedIcon(QStringLiteral("code.svg"));
    if (type == QStringLiteral("Texture") || type == QStringLiteral("Sprite")
        || QStringList{"png", "jpg", "jpeg", "bmp", "tga", "psd", "hdr"}.contains(ext))
        return editorThemedIcon(QStringLiteral("image.svg"));
    if (type == QStringLiteral("Scene") || ext == QStringLiteral("doscn"))
        return editorThemedIcon(QStringLiteral("scene.svg"));
    if (type == QStringLiteral("Mesh") || type == QStringLiteral("Prefab")
        || QStringList{"fbx", "obj", "gltf", "glb", "prefab"}.contains(ext))
        return editorThemedIcon(QStringLiteral("box.svg"));
    if (type == QStringLiteral("Material") || ext == QStringLiteral("domat"))
        return editorThemedIcon(QStringLiteral("material.svg"));
    if (QStringList{"wav", "ogg", "mp3", "flac"}.contains(ext))
        return editorThemedIcon(QStringLiteral("audio.svg"));
    if (ext == QStringLiteral("tsx") || type == QStringLiteral("Tileset"))
        return editorThemedIcon(QStringLiteral("grid.svg"));
    if (QStringList{"tmj", "tmx"}.contains(ext)) return editorThemedIcon(QStringLiteral("map.svg"));
    if (QStringList{"shader", "hlsl", "glsl", "json"}.contains(ext)) return editorThemedIcon(QStringLiteral("code.svg"));
    return editorThemedIcon(QStringLiteral("file.svg"));
}

} // namespace cakery
