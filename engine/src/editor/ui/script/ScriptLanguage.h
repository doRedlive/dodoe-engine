// do@Redlive
#pragma once
#include "dopch.h"

#include <QFileInfo>
#include <QString>

namespace cakery {

enum class ScriptLanguage {
    CSharp,
    Lua,
    Python
};

inline ScriptLanguage scriptLanguageForPath(const QString& path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QStringLiteral("lua")) return ScriptLanguage::Lua;
    if (suffix == QStringLiteral("py")) return ScriptLanguage::Python;
    return ScriptLanguage::CSharp;
}

inline bool isSupportedScriptPath(const QString& path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return suffix == QStringLiteral("cs") || suffix == QStringLiteral("lua")
        || suffix == QStringLiteral("py");
}

} // namespace cakery
