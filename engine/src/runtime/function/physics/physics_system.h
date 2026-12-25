// do@Redlive

#pragma once

#include "dopch.h"

#include "physics2d_world.h"
#include "physics_world.h"

namespace dodoe {

    struct PhysicsSystemCreateInfo {
        Float gravity{-9.8f};
        Int sub_step_count{1};
        Float fixed_dt{1.0f / 60.0f};
        Int max_sub_steps{2};
        Bool enable_3d{true};
        Int worker_threads{0};
    };

    class PhysicsSystem : public Managed<PhysicsSystem, PhysicsSystemCreateInfo> {
        friend class Managed<PhysicsSystem, PhysicsSystemCreateInfo>;

        Scope<Physics2DWorld> m_world_2d{nullptr};
        Scope<PhysicsWorld> m_world_3d{nullptr};

        std::function<void()> m_fixed_update_callback{nullptr};
        Float m_fixed_dt{1.0f / 60.0f};
        Int m_max_sub_steps{2};
        Int m_sub_step_count{1};
        Float m_accumulator{0.0f};
        Int m_last_step_count{0};

    public:
        void step(Float dt);
        // Advances exactly one fixed step (gameplay FixedUpdate + both worlds), ignoring the accumulator.
        void stepFixed();
        // Clears accumulated time so a stopped/restarted session starts from a clean timestep.
        void resetTime();

        void setFixedUpdateCallback(std::function<void()> callback) { m_fixed_update_callback = std::move(callback); }

        [[nodiscard]] Float getFixedDt() const { return m_fixed_dt; }
        [[nodiscard]] Int getLastStepCount() const { return m_last_step_count; }
        [[nodiscard]] Int getSubStepCount() const { return m_sub_step_count; }

        [[nodiscard]] Physics2DWorld* getWorld2d() { return m_world_2d.get(); }
        [[nodiscard]] const Physics2DWorld* getWorld2d() const { return m_world_2d.get(); }
        [[nodiscard]] PhysicsWorld* getWorld3d() { return m_world_3d.get(); }
        [[nodiscard]] const PhysicsWorld* getWorld3d() const { return m_world_3d.get(); }

    private:
        Bool initialize(const PhysicsSystemCreateInfo& create_info);
        void shutdown();
    };

} // dodoe
