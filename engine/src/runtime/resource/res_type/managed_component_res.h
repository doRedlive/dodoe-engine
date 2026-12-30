// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/meta/serializer/serializer.h"
#include "runtime/core/object/pptr.h"
#include "runtime/function/script/cake_script.h"

REFLECTION_TYPE(ManagedComponentRes)

namespace dodoe {

    CLASS(ManagedComponentRes, Fields) {
        REFLECTION_BODY(ManagedComponentRes);

    public:
        META(Enable)
        PPtr<CakeScript> m_script{};
        META(Enable)
        String m_type_name;
        META(Enable)
        String m_component;
    };

    template<>
    Json Serializer::write(const ManagedComponentRes& instance);
    template<>
    ManagedComponentRes& Serializer::read(const Json& json_context, ManagedComponentRes& instance);

} // dodoe
