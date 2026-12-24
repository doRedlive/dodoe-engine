// do@Redlive

#pragma once

#include "dopch.h"

#include "physics_types.h"
#include "runtime/core/object/object.h"

namespace dodoe {

    class PhysicsMaterialAsset;
    class DODOE_API PhysicsMaterial : public Object {
        Float m_friction{ 0.5f };
        Float m_restitution{ 0.0f };
        CombineMode m_friction_combine{ CombineMode::GeometricMean };
        CombineMode m_restitution_combine{ CombineMode::Maximum };
        Float m_restitution_threshold{ 1.0f };
        Float m_rolling_friction{ 0.0f };

    public:
        PhysicsMaterial() = default;
        explicit PhysicsMaterial(const ObjectID& id)
            : Object(id) {}

        [[nodiscard]] const char* getObjectTypeName() const override { return "PhysicsMaterial"; }

        void setFriction(const Float value) { m_friction = value; }
        void setRestitution(const Float value) { m_restitution = value; }
        void setFrictionCombine(const CombineMode mode) { m_friction_combine = mode; }
        void setRestitutionCombine(const CombineMode mode) { m_restitution_combine = mode; }
        void setRestitutionThreshold(const Float value) { m_restitution_threshold = value; }
        void setRollingFriction(const Float value) { m_rolling_friction = value; }

        [[nodiscard]] Float getFriction() const { return m_friction; }
        [[nodiscard]] Float getRestitution() const { return m_restitution; }
        [[nodiscard]] CombineMode getFrictionCombine() const { return m_friction_combine; }
        [[nodiscard]] CombineMode getRestitutionCombine() const { return m_restitution_combine; }
        [[nodiscard]] Float getRestitutionThreshold() const { return m_restitution_threshold; }
        [[nodiscard]] Float getRollingFriction() const { return m_rolling_friction; }

        [[nodiscard]] Bool loadFromJson(const String& absolute_path);
        [[nodiscard]] Bool saveToJson(const String& absolute_path) const;

        [[nodiscard]] static PhysicsMaterial* Create(const ObjectID& id, const PhysicsMaterialAsset& asset);
        static void Shutdown();
    };

} // dodoe
