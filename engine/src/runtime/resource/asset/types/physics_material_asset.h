// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/resource/asset/asset.h"

REFLECTION_TYPE(PhysicsMaterialAsset)

namespace dodoe {

    CLASS(PhysicsMaterialAsset, WhiteListFields) : public Asset {
        REFLECTION_BODY(PhysicsMaterialAsset)

        META(Enable)
        Float m_friction{ 0.5f };
        META(Enable)
        Float m_restitution{ 0.0f };
        META(Enable)
        Int32 m_friction_combine{ 0 };
        META(Enable)
        Int32 m_restitution_combine{ 3 };
        META(Enable)
        Float m_restitution_threshold{ 1.0f };
        META(Enable)
        Float m_rolling_friction{ 0.0f };

    public:
        static constexpr AssetType kStaticType = AssetType::PhysicsMaterial;

        PhysicsMaterialAsset() { m_meta.type = AssetType::PhysicsMaterial; }

        [[nodiscard]] Bool loadFromSource(const String& absolute_source_path) override;
        void unloadRuntime() override;
        [[nodiscard]] Bool isReadOnly() const override { return false; }
        [[nodiscard]] Bool saveToSource(const String& absolute_path) const override;

        [[nodiscard]] Float getFriction() const { return m_friction; }
        [[nodiscard]] Float getRestitution() const { return m_restitution; }
        [[nodiscard]] Int32 getFrictionCombine() const { return m_friction_combine; }
        [[nodiscard]] Int32 getRestitutionCombine() const { return m_restitution_combine; }
        [[nodiscard]] Float getRestitutionThreshold() const { return m_restitution_threshold; }
        [[nodiscard]] Float getRollingFriction() const { return m_rolling_friction; }
    };

} // dodoe
