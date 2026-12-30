#pragma once

#include "runtime\resource\res_type\managed_component_res.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const ManagedComponentRes& instance);

template<>
ManagedComponentRes& Serializer::read(const Json& json_context, ManagedComponentRes& instance);

} // namespace dodoe


