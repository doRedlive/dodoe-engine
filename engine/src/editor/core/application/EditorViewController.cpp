// do@Redlive

#include "dopch.h"

#include "EditorViewController.h"

#include "core/EditorSession.h"

namespace cakery {

EditorViewController::EditorViewController(EditorSession& session)
    : m_session(session)
{
    m_cameraSubscription = ScopedConnection(
        m_session.cameraModeChanged,
        m_session.cameraModeChanged.connect([this](const String&) { refreshCamera(); }));
    m_gizmoSubscription = ScopedConnection(
        m_session.gizmoModeChanged,
        m_session.gizmoModeChanged.connect([this](const String&) { refreshGizmo(); }));
    m_gizmoPivotSubscription = ScopedConnection(
        m_session.gizmoPivotChanged,
        m_session.gizmoPivotChanged.connect([this](const String&) { refreshGizmoPivot(); }));
    m_gizmoSpaceSubscription = ScopedConnection(
        m_session.gizmoSpaceChanged,
        m_session.gizmoSpaceChanged.connect([this](const String&) { refreshGizmoSpace(); }));
    refreshCamera();
    refreshGizmo();
    refreshGizmoPivot();
    refreshGizmoSpace();
}

EditorViewController::~EditorViewController() = default;

void EditorViewController::setCamera2D(bool ortho)
{
    m_session.execute(CameraModeCommand{ortho});
}

void EditorViewController::setGizmoMode(GizmoMode mode)
{
    m_session.execute(GizmoModeCommand{mode});
}

void EditorViewController::setGizmoSnap(bool enabled)
{
    m_session.execute(GizmoSnapCommand{enabled});
}

void EditorViewController::setGizmoSnapStep(float translate, float rotate, float scale)
{
    m_session.execute(GizmoSnapStepCommand{translate, rotate, scale});
}

void EditorViewController::setGizmoPivotCenter(bool center)
{
    m_session.execute(GizmoPivotCommand{center});
}

void EditorViewController::setGizmoLocalSpace(bool local)
{
    m_session.execute(GizmoSpaceCommand{local});
}

void EditorViewController::refreshCamera()
{
    m_is2D = m_session.cameraMode() == "2d";
    cameraChanged.fire();
}

void EditorViewController::refreshGizmo()
{
    m_gizmoMode = gizmoModeFromName(m_session.gizmoMode());
    gizmoChanged.fire(m_gizmoMode);
}

void EditorViewController::refreshGizmoPivot()
{
    m_pivotCenter = m_session.gizmoPivot() == "center";
    gizmoPivotChanged.fire();
}

void EditorViewController::refreshGizmoSpace()
{
    m_localSpace = m_session.gizmoSpace() == "local";
    gizmoSpaceChanged.fire();
}

} // namespace cakery
