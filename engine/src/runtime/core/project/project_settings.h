// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/application_types.h"
#include "runtime/core/meta/reflection/reflection.h"
#include "runtime/core/utils/json.h"
#include "runtime/function/render/render_settings.h"

REFLECTION_TYPE(PhysicsSettings)
REFLECTION_TYPE(Scene2DSettings)
REFLECTION_TYPE(ApplicationSettings)
REFLECTION_TYPE(WindowSettings)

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

    STRUCT(Scene2DSettings, WhiteListFields) {
        REFLECTION_BODY(Scene2DSettings)

        META(Enable, Range(1, 10000), Tooltip("Pixels per world unit for new textures, sprites and tilemaps"))
        Float default_pixels_per_unit{100.0f};
    };

    STRUCT(ApplicationSettings, WhiteListFields) {
        REFLECTION_BODY(ApplicationSettings)

        META(Enable)
        String name{"Dodoe Engine"};
        META(Enable)
        AppMode app_mode{AppMode::Game};
        META(Enable)
        EngineMode engine_mode{EngineMode::Full};
        META(Enable)
        Bool enable_script_system{true};
    };

    STRUCT(WindowSettings, WhiteListFields) {
        REFLECTION_BODY(WindowSettings)

        META(Enable, Range(320, 7680))
        UInt32 width{1920};
        META(Enable, Range(240, 4320))
        UInt32 height{1080};
        META(Enable)
        Bool resizeable{true};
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

        [[nodiscard]] ApplicationSettings getApplicationSettings() const;
        Bool setApplicationSettings(const ApplicationSettings& settings);

        [[nodiscard]] WindowSettings getWindowSettings() const;
        Bool setWindowSettings(const WindowSettings& settings);

        [[nodiscard]] RenderSettingsInitInfo getRenderingSettings() const;
        Bool setRenderingSettings(const RenderSettingsInitInfo& settings);

        [[nodiscard]] PhysicsSettings getPhysicsSettings() const;
        Bool setPhysicsSettings(const PhysicsSettings& settings);

        [[nodiscard]] Scene2DSettings getScene2DSettings() const;
        Bool setScene2DSettings(const Scene2DSettings& settings);
        [[nodiscard]] Float getDefaultPixelsPerUnit() const;

    private:
        ProjectSettings();
    };

} // dodoe
