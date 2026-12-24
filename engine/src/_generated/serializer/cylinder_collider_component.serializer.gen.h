#pragma once

#include "runtime\function\world\components\cylinder_collider_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const CylinderColliderComponent& instance);

template<>
CylinderColliderComponent& Serializer::read(const Json& json_context, CylinderColliderComponent& instance);

} // namespace dodoe


