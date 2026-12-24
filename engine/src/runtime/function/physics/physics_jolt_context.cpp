// do@Redlive

#include "physics_jolt_context.h"

#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/RegisterTypes.h>

namespace dodoe {

    namespace {

        std::mutex s_jolt_context_mutex{};
        Int s_jolt_context_ref_count{ 0 };

    } // namespace

    void JoltContext::Acquire() {
        std::lock_guard<std::mutex> lock(s_jolt_context_mutex);
        if (s_jolt_context_ref_count == 0) {
            JPH::RegisterDefaultAllocator();
            JPH::Factory::sInstance = new JPH::Factory();
            JPH::RegisterTypes();
        }
        ++s_jolt_context_ref_count;
    }

    void JoltContext::Release() {
        std::lock_guard<std::mutex> lock(s_jolt_context_mutex);
        if (s_jolt_context_ref_count <= 0) {
            return;
        }
        --s_jolt_context_ref_count;
        if (s_jolt_context_ref_count == 0) {
            JPH::UnregisterTypes();
            delete JPH::Factory::sInstance;
            JPH::Factory::sInstance = nullptr;
        }
    }

} // dodoe
