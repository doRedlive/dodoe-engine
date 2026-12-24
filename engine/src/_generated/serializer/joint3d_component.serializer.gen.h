#pragma once

#include "runtime\function\world\components\joint3d_component.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const Joint3DComponent& instance);

template<>
Joint3DComponent& Serializer::read(const Json& json_context, Joint3DComponent& instance);

} // namespace dodoe


