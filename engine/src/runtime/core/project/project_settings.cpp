// do@Redlive

#include "project_settings.h"

#include "_generated/serializer/all_serializer.h"
#include "runtime/core/meta/serializer/serializer.h"

#include <cmath>
#include <fstream>

namespace dodoe {

    ProjectSettings& ProjectSettings::Self() {
        static ProjectSettings settings;
        return settings;
    }

    ProjectSettings::ProjectSettings() {
        m_document = Json::object();
    }

    void ProjectSettings::load(const FsPath& project_directory) {
        m_file_path = project_directory / "ProjectSettings" / "ProjectSettings.json";
        m_document = Json::object();

        if (!std::filesystem::exists(m_file_path)) {
            return;
        }

        try {
            std::ifstream fin(m_file_path);
            if (!fin.is_open()) {
                return;
            }
            fin >> m_document;
        } catch (const Json::exception& e) {
            DO_ERROR("Failed to parse ProjectSettings.json {}: {}", m_file_path.string(), e.what());
            m_document = Json::object();
        }

        if (!m_document.is_object()) {
            m_document = Json::object();
        }
    }

    bool ProjectSettings::save() {
        if (m_file_path.empty()) {
            DO_ERROR("ProjectSettings::Save called before Load");
            return false;
        }

        std::error_code ec;
        std::filesystem::create_directories(m_file_path.parent_path(), ec);

        std::ofstream fout(m_file_path);
        if (!fout.is_open()) {
            DO_ERROR("Failed to open ProjectSettings.json for writing: {}", m_file_path.string());
            return false;
        }
        fout << m_document.dump(4);
        return true;
    }

    const Json& ProjectSettings::findSection(const String& name) const {
        static const Json kEmpty = Json::object();
        if (!m_document.is_object()) {
            return kEmpty;
        }
        const auto it = m_document.find(name);
        if (it == m_document.end() || !it->is_object()) {
            return kEmpty;
        }
        return *it;
    }

    Json& ProjectSettings::getSection(const String& name) {
        Json& section = m_document[name];
        if (!section.is_object()) {
            section = Json::object();
        }
        return section;
    }

    ApplicationSettings ProjectSettings::getApplicationSettings() const {
        ApplicationSettings settings;
        Serializer::read(findSection("Application"), settings);
        return settings;
    }

    Bool ProjectSettings::setApplicationSettings(const ApplicationSettings& settings) {
        getSection("Application") = Serializer::write(settings);
        return save();
    }

    WindowSettings ProjectSettings::getWindowSettings() const {
        WindowSettings settings;
        Serializer::read(findSection("Window"), settings);
        return settings;
    }

    Bool ProjectSettings::setWindowSettings(const WindowSettings& settings) {
        getSection("Window") = Serializer::write(settings);
        return save();
    }

    RenderSettingsInitInfo ProjectSettings::getRenderingSettings() const {
        RenderSettingsInitInfo settings;
        Serializer::read(findSection("Rendering"), settings);
        return settings;
    }

    Bool ProjectSettings::setRenderingSettings(const RenderSettingsInitInfo& settings) {
        getSection("Rendering") = Serializer::write(settings);
        return save();
    }

    PhysicsSettings ProjectSettings::getPhysicsSettings() const {
        PhysicsSettings settings;
        Serializer::read(findSection("Physics"), settings);
        return settings;
    }

    Bool ProjectSettings::setPhysicsSettings(const PhysicsSettings& settings) {
        getSection("Physics") = Serializer::write(settings);
        return save();
    }

    Scene2DSettings ProjectSettings::getScene2DSettings() const {
        Scene2DSettings settings;
        Serializer::read(findSection("2D"), settings);
        if (!std::isfinite(settings.default_pixels_per_unit) || settings.default_pixels_per_unit <= 0.0f) {
            settings.default_pixels_per_unit = 100.0f;
        }
        return settings;
    }

    Bool ProjectSettings::setScene2DSettings(const Scene2DSettings& settings) {
        getSection("2D") = Serializer::write(settings);
        return save();
    }

    Float ProjectSettings::getDefaultPixelsPerUnit() const {
        return getScene2DSettings().default_pixels_per_unit;
    }

} // dodoe
