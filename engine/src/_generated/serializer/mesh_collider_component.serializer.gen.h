#pragma once

#include "runtime\function\world\components\mesh_collider_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const MeshColliderComponent& instance);

template<>
MeshColliderComponent& Serializer::read(const Json& json_context, MeshColliderComponent& instance);

} // namespace dodoe


