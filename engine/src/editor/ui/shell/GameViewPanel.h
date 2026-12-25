// do@Redlive
#pragma once
#include "dopch.h"

#include <QWidget>

#include "core/Signal.h"

class QComboBox;
class QLabel;
class QToolButton;

namespace cakery {

class EditorWorkspaceContext;

class GameViewPanel : public QWidget {
    Q_OBJECT
public:
    explicit GameViewPanel(EditorWorkspaceContext& context, QWidget* parent = nullptr);

    [[nodiscard]] QWidget* viewportHost() const { return m_viewportHost; }
    [[nodiscard]] double aspectRatio() const;

signals:
    void aspectChanged();

private:
    void refreshControls();

    EditorWorkspaceContext& m_context;
    QWidget* m_viewportHost = nullptr;
    QComboBox* m_aspectCombo = nullptr;
    QLabel* m_stateLabel = nullptr;
    ScopedConnection m_playSubscription;
};

} // namespace cakery
