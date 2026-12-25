// do@Redlive
#pragma once
#include "dopch.h"

#include <QString>
#include <QWidget>

#include <functional>


class QPushButton;
class QLabel;

namespace cakery {

class EditorJsonWidget;

class SettingsPanel : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPanel(QWidget* parent = nullptr);

    void setHeader(const QString& title, const QString& description);
    void setFilePath(const QString& path);
    void setFallback(std::function<Json()> fallback);
    void reload();
    Json value() const;

signals:
    void saved();

private:
    void save();

    EditorJsonWidget* m_editor = nullptr;
    QWidget* m_header = nullptr;
    QLabel* m_titleLabel = nullptr;
    QLabel* m_descriptionLabel = nullptr;
    QString m_filePath;
    std::function<Json()> m_fallback;
};

} // namespace cakery
