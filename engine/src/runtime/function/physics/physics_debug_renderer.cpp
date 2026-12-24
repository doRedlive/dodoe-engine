// do@Redlive

#include "physics_debug_renderer.h"

#include "physics_debug.h"
#include "physics_jolt_util.h"

namespace dodoe {

    JoltDebugRendererImpl::JoltDebugRendererImpl(PhysicsDebugger* debugger) : m_debugger(debugger) {
        Initialize();
    }

    void JoltDebugRendererImpl::DrawLine(const JPH::RVec3Arg inFrom, const JPH::RVec3Arg inTo,
                                         const JPH::ColorArg inColor) {
        if (m_debugger) {
            m_debugger->drawLine(jolt_util::ToVector3(inFrom), jolt_util::ToVector3(inTo),
                                 jolt_util::ColorToRgba32(inColor));
        }
    }

    void JoltDebugRendererImpl::DrawTriangle(const JPH::RVec3Arg inV1, const JPH::RVec3Arg inV2,
                                             const JPH::RVec3Arg inV3, const JPH::ColorArg inColor,
                                             ECastShadow inCastShadow) {
        (void)inCastShadow;
        DrawLine(inV1, inV2, inColor);
        DrawLine(inV2, inV3, inColor);
        DrawLine(inV3, inV1, inColor);
    }

    void JoltDebugRendererImpl::DrawText3D(const JPH::RVec3Arg, const JPH::string_view&, const JPH::ColorArg,
                                           const Float) {
    }

    JPH::DebugRenderer::Batch JoltDebugRendererImpl::CreateTriangleBatch(const JPH::DebugRenderer::Triangle*,
                                                                         const Int) {
        return JPH::DebugRenderer::Batch();
    }

    JPH::DebugRenderer::Batch JoltDebugRendererImpl::CreateTriangleBatch(const JPH::DebugRenderer::Vertex*,
                                                                         const Int, const JPH::uint32*,
                                                                         const Int) {
        return JPH::DebugRenderer::Batch();
    }

    void JoltDebugRendererImpl::DrawGeometry(const JPH::RMat44Arg, const JPH::AABox&, const Float,
                                             const JPH::ColorArg, const JPH::DebugRenderer::GeometryRef&,
                                             const JPH::DebugRenderer::ECullMode,
                                             const JPH::DebugRenderer::ECastShadow,
                                             const JPH::DebugRenderer::EDrawMode) {
    }

} // dodoe
