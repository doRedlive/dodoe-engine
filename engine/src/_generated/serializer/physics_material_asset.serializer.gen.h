#pragma once

#include "runtime\resource\asset\types\physics_material_asset.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

template<>
Json Serializer::write(const PhysicsMaterialAsset& instance);

template<>
PhysicsMaterialAsset& Serializer::read(const Json& json_context, PhysicsMaterialAsset& instance);

} // namespace dodoe


