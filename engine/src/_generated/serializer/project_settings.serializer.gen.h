#pragma once

#include "runtime\core\project\project_settings.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const PhysicsSettings& instance);

template<>
PhysicsSettings& Serializer::read(const Json& json_context, PhysicsSettings& instance);
template<>
Json Serializer::write(const Scene2DSettings& instance);

template<>
Scene2DSettings& Serializer::read(const Json& json_context, Scene2DSettings& instance);
template<>
Json Serializer::write(const ApplicationSettings& instance);

template<>
ApplicationSettings& Serializer::read(const Json& json_context, ApplicationSettings& instance);
template<>
Json Serializer::write(const WindowSettings& instance);

template<>
WindowSettings& Serializer::read(const Json& json_context, WindowSettings& instance);

} // namespace dodoe


