// do@Redlive

#include "physics_system.h"

#include <cmath>

namespace dodoe {

    void PhysicsSystem::step(const Float dt) {
        m_accumulator += dt;
        m_last_step_count = 0;
        const Int max_steps_2d = m_precision_2d.max_sub_steps;
        const Int max_steps_3d = m_precision_3d.max_sub_steps;
        const Int max_steps = std::max(max_steps_2d, max_steps_3d);
        while (m_accumulator >= m_fixed_dt && m_last_step_count < max_steps) {
            if (m_fixed_update_callback) {
                m_fixed_update_callback();
            }
            if (m_world_2d && m_last_step_count < max_steps_2d) {
                m_world_2d->simulate(m_fixed_dt);
            }
            if (m_world_3d && m_last_step_count < max_steps_3d) {
                m_world_3d->simulate(m_fixed_dt);
            }
            m_accumulator -= m_fixed_dt;
            ++m_last_step_count;
        }
        if (m_last_step_count == max_steps && m_accumulator >= m_fixed_dt) {
            m_accumulator = std::fmod(m_accumulator, m_fixed_dt);
        }
    }

    void PhysicsSystem::stepFixed() {
        m_last_step_count = 0;
        if (m_fixed_update_callback) {
            m_fixed_update_callback();
        }
        if (m_world_2d) {
            m_world_2d->simulate(m_fixed_dt);
        }
        if (m_world_3d) {
            m_world_3d->simulate(m_fixed_dt);
        }
        m_last_step_count = 1;
        m_accumulator = 0.0f;
    }

    void PhysicsSystem::resetTime() {
        m_accumulator = 0.0f;
        m_last_step_count = 0;
        if (m_world_2d) {
            m_world_2d->resetAccumulator();
        }
        if (m_world_3d) {
            m_world_3d->resetAccumulator();
        }
    }

    Bool PhysicsSystem::initialize(const PhysicsSystemCreateInfo& create_info) {
        const PhysicsSettings& settings = create_info.settings;
        m_fixed_dt = std::isfinite(settings.fixed_dt) && settings.fixed_dt > 0.0f ? settings.fixed_dt : 1.0f / 60.0f;
        const Float gravity = std::isfinite(settings.gravity) ? settings.gravity : -9.8f;
        m_precision_2d.sub_step_count = std::max(settings.sub_step_count_2d, 1);
        m_precision_2d.max_sub_steps = std::max(settings.max_sub_steps_2d, 1);
        m_precision_3d.sub_step_count = std::max(settings.sub_step_count_3d, 1);
        m_precision_3d.max_sub_steps = std::max(settings.max_sub_steps_3d, 1);

        Physics2DWorldCreateInfo world2d_create_info;
        world2d_create_info.gravity = gravity;
        world2d_create_info.sub_step_count = m_precision_2d.sub_step_count;
        world2d_create_info.fixed_dt = m_fixed_dt;
        world2d_create_info.max_sub_steps = m_precision_2d.max_sub_steps;
        m_world_2d = Physics2DWorld::Create(world2d_create_info);
        if (!m_world_2d) {
            return false;
        }

        if (create_info.enable_3d) {
            PhysicsWorldCreateInfo world3d_create_info;
            world3d_create_info.gravity = Vector3f(0.0f, gravity, 0.0f);
            world3d_create_info.fixed_dt = m_fixed_dt;
            world3d_create_info.max_sub_steps = m_precision_3d.max_sub_steps;
            world3d_create_info.sub_step_count = m_precision_3d.sub_step_count;
            world3d_create_info.worker_threads = settings.worker_threads;
            m_world_3d = PhysicsWorld::Create(world3d_create_info);
            if (!m_world_3d) {
                return false;
            }
        }
        return true;
    }

    void PhysicsSystem::shutdown() {
        Physics2DWorld::Destroy(m_world_2d);
        PhysicsWorld::Destroy(m_world_3d);
    }

} // dodoe
