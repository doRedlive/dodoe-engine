// do@Redlive
#pragma once
#include "dopch.h"

#include "core/bridge/EditorCommands.h"
#include "core/Signal.h"

namespace cakery {

class EditorSession;

class EditorViewController {
public:
    explicit EditorViewController(EditorSession& session);
    ~EditorViewController();

    bool is2D() const { return m_is2D; }
    GizmoMode gizmoMode() const { return m_gizmoMode; }
    bool isPivotCenter() const { return m_pivotCenter; }
    bool isLocalSpace() const { return m_localSpace; }

    void setCamera2D(bool ortho);
    void setGizmoMode(GizmoMode mode);
    void setGizmoSnap(bool enabled);
    void setGizmoSnapStep(float translate, float rotate, float scale);
    void setGizmoPivotCenter(bool center);
    void setGizmoLocalSpace(bool local);

    Signal<> cameraChanged;
    Signal<GizmoMode> gizmoChanged;
    Signal<> gizmoPivotChanged;
    Signal<> gizmoSpaceChanged;

private:
    void refreshCamera();
    void refreshGizmo();
    void refreshGizmoPivot();
    void refreshGizmoSpace();

    EditorSession& m_session;
    bool m_is2D = false;
    GizmoMode m_gizmoMode = GizmoMode::Translate;
    bool m_pivotCenter = false;
    bool m_localSpace = false;
    ScopedConnection m_cameraSubscription;
    ScopedConnection m_gizmoSubscription;
    ScopedConnection m_gizmoPivotSubscription;
    ScopedConnection m_gizmoSpaceSubscription;
};

} // namespace cakery
