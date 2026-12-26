// do@Redlive

#pragma once

#include "dopch.h"

#include "physics2d_world.h"
#include "physics_world.h"
#include "runtime/core/project/project_settings.h"

namespace dodoe {

    struct PhysicsWorldPrecision {
        Int sub_step_count{1};
        Int max_sub_steps{4};
    };

    struct PhysicsSystemCreateInfo {
        PhysicsSettings settings{};
        Bool enable_3d{true};
    };

    class PhysicsSystem : public Managed<PhysicsSystem, PhysicsSystemCreateInfo> {
        friend class Managed<PhysicsSystem, PhysicsSystemCreateInfo>;

        Scope<Physics2DWorld> m_world_2d{nullptr};
        Scope<PhysicsWorld> m_world_3d{nullptr};

        std::function<void()> m_fixed_update_callback{nullptr};
        Float m_fixed_dt{1.0f / 60.0f};
        PhysicsWorldPrecision m_precision_2d{4, 4};
        PhysicsWorldPrecision m_precision_3d{1, 4};
        Float m_accumulator{0.0f};
        Int m_last_step_count{0};

    public:
        void step(Float dt);
        void stepFixed();
        void resetTime();

        void setFixedUpdateCallback(std::function<void()> callback) { m_fixed_update_callback = std::move(callback); }

        [[nodiscard]] Float getFixedDt() const { return m_fixed_dt; }
        [[nodiscard]] Int getLastStepCount() const { return m_last_step_count; }
        [[nodiscard]] Int getSubStepCount() const { return m_precision_3d.sub_step_count; }
        [[nodiscard]] const PhysicsWorldPrecision& getPrecision2d() const { return m_precision_2d; }
        [[nodiscard]] const PhysicsWorldPrecision& getPrecision3d() const { return m_precision_3d; }

        [[nodiscard]] Physics2DWorld* getWorld2d() { return m_world_2d.get(); }
        [[nodiscard]] const Physics2DWorld* getWorld2d() const { return m_world_2d.get(); }
        [[nodiscard]] PhysicsWorld* getWorld3d() { return m_world_3d.get(); }
        [[nodiscard]] const PhysicsWorld* getWorld3d() const { return m_world_3d.get(); }

    private:
        Bool initialize(const PhysicsSystemCreateInfo& create_info);
        void shutdown();
    };

} // dodoe
