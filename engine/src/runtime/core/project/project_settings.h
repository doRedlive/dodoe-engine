// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"

REFLECTION_TYPE(PhysicsSettings)

namespace dodoe {

    STRUCT(PhysicsSettings, WhiteListFields) {
        REFLECTION_BODY(PhysicsSettings)

        META(Enable)
        Float gravity{-9.8f};
        META(Enable)
        Float fixed_dt{1.0f / 60.0f};
        META(Enable)
        Int32 worker_threads{0};
        META(Enable)
        Int32 sub_step_count_2d{4};
        META(Enable)
        Int32 max_sub_steps_2d{4};
        META(Enable)
        Int32 sub_step_count_3d{1};
        META(Enable)
        Int32 max_sub_steps_3d{4};
    };

    class DODOE_API ProjectSettings {
        Json m_document{};
        FsPath m_file_path{};
    public:
        static ProjectSettings& Self();

        void load(const FsPath& project_directory);
        bool save();

        [[nodiscard]] const Json& findSection(const String& name) const;
        [[nodiscard]] Json& getSection(const String& name);

        [[nodiscard]] PhysicsSettings getPhysicsSettings() const;
        Bool setPhysicsSettings(const PhysicsSettings& settings);

    private:
        ProjectSettings();
    };

} // dodoe
