// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/object/object.h"

namespace dodoe {

    class CakeScriptAsset;

    class DODOE_API CakeScript final : public Object {
        String m_source_path{};
        String m_source{};

    public:
        CakeScript() = default;
        explicit CakeScript(const ObjectID& id)
            : Object(id) {}

        [[nodiscard]] const char* getObjectTypeName() const override { return "CakeScript"; }
        [[nodiscard]] const String& getSourcePath() const { return m_source_path; }
        [[nodiscard]] const String& getSource() const { return m_source; }
        void setSourcePath(const String& source_path) { m_source_path = source_path; }
        void setSource(const String& source) { m_source = source; }

        [[nodiscard]] static CakeScript* Create(const ObjectID& id, const CakeScriptAsset& asset);
        static void Shutdown();
    };

}
