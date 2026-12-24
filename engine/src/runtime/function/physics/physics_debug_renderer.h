// do@Redlive

#pragma once

#include "dopch.h"

#include <Jolt/Jolt.h>

#include <Jolt/Renderer/DebugRenderer.h>

namespace dodoe {

    class PhysicsDebugger;

    class JoltDebugRendererImpl final : public JPH::DebugRenderer {
    private:
        PhysicsDebugger* m_debugger{ nullptr };

    public:
        explicit JoltDebugRendererImpl(PhysicsDebugger* debugger);

        void DrawLine(JPH::RVec3Arg inFrom, JPH::RVec3Arg inTo, JPH::ColorArg inColor) override;
        void DrawTriangle(JPH::RVec3Arg inV1, JPH::RVec3Arg inV2, JPH::RVec3Arg inV3,
                          JPH::ColorArg inColor, ECastShadow inCastShadow) override;
        void DrawText3D(JPH::RVec3Arg inPosition, const JPH::string_view& inString,
                        JPH::ColorArg inColor, Float inHeight) override;

        Batch CreateTriangleBatch(const Triangle* inTriangles, Int inTriangleCount) override;
        Batch CreateTriangleBatch(const Vertex* inVertices, Int inVertexCount,
                                  const JPH::uint32* inIndices, Int inIndexCount) override;
        void DrawGeometry(JPH::RMat44Arg inModelMatrix, const JPH::AABox& inWorldSpaceBounds,
                          Float inLODScaleSq, JPH::ColorArg inModelColor,
                          const GeometryRef& inGeometry, ECullMode inCullMode,
                          ECastShadow inCastShadow, EDrawMode inDrawMode) override;
    };

} // dodoe
