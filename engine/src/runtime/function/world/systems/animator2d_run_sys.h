// do@Redlive

#pragma once

#include "dopch.h"

#include "system.h"

namespace dodoe {

    class Animator2DRunSystem final : public System {
    public:
        ~Animator2DRunSystem() override;

        [[nodiscard]] SystemAccess getAccess() const override;

        void update(Registry& reg, float dt) override;
    };

} // dodoe
