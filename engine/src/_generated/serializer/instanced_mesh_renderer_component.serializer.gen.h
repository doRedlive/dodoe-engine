#pragma once

#include "runtime\function\world\components\instanced_mesh_renderer_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const InstancedMeshRendererInstance& instance);

template<>
InstancedMeshRendererInstance& Serializer::read(const Json& json_context, InstancedMeshRendererInstance& instance);
template<>
Json Serializer::write(const InstancedMeshRendererComponent& instance);

template<>
InstancedMeshRendererComponent& Serializer::read(const Json& json_context, InstancedMeshRendererComponent& instance);

} // namespace dodoe


