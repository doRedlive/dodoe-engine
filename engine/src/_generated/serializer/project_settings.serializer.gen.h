#pragma once

#include "runtime\core\project\project_settings.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const PhysicsSettings& instance);

template<>
PhysicsSettings& Serializer::read(const Json& json_context, PhysicsSettings& instance);

} // namespace dodoe


