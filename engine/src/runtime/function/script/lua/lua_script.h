// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/object/object.h"

namespace dodoe {

    class LuaScriptAsset;

    class DODOE_API LuaScript final : public Object {
        String m_source_path{};
        String m_source{};

    public:
        LuaScript() = default;
        explicit LuaScript(const ObjectID& id)
            : Object(id) {}

        [[nodiscard]] const char* getObjectTypeName() const override { return "LuaScript"; }
        [[nodiscard]] const String& getSourcePath() const { return m_source_path; }
        [[nodiscard]] const String& getSource() const { return m_source; }
        void setSourcePath(const String& source_path) { m_source_path = source_path; }
        void setSource(const String& source) { m_source = source; }

        [[nodiscard]] static LuaScript* Create(const ObjectID& id, const LuaScriptAsset& asset);
        static void Shutdown();
    };

}
