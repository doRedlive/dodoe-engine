#pragma once

#include "runtime\function\world\components\convex_hull_collider_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const ConvexHullColliderComponent& instance);

template<>
ConvexHullColliderComponent& Serializer::read(const Json& json_context, ConvexHullColliderComponent& instance);

} // namespace dodoe


