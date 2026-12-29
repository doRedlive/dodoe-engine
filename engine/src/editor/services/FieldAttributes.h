#include "dopch.h"

#pragma once

namespace dodoe {
    class TypeMeta;
}

namespace cakery {

class FieldAttributeRegistry {
public:
    FieldAttributeRegistry();

    void applyTo(dodoe::TypeMeta& meta, const String& typeName, const dodoe::Json& inspectors);
};

} // namespace cakery
