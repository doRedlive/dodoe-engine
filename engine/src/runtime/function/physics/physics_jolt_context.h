// do@Redlive

#pragma once

#include "dopch.h"

namespace dodoe {

    class JoltContext {
    public:
        JoltContext() = delete;

        static void Acquire();
        static void Release();
    };

} // dodoe
