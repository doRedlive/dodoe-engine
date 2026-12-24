// do@Redlive

#include "physics_material_asset.h"

#include "runtime/core/meta/serializer/serializer.h"

namespace dodoe {

    Bool PhysicsMaterialAsset::loadFromSource(const String& absolute_source_path) {
        std::ifstream file(absolute_source_path.c_str());
        if (!file.is_open()) {
            return false;
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        Json json;
        try {
            json = Json::parse(buffer.str());
        } catch (const Json::exception&) {
            return false;
        }
        if (json.contains("friction")) {
            Serializer::read(json["friction"], m_friction);
        }
        if (json.contains("restitution")) {
            Serializer::read(json["restitution"], m_restitution);
        }
        if (json.contains("friction_combine")) {
            Serializer::read(json["friction_combine"], m_friction_combine);
        }
        if (json.contains("restitution_combine")) {
            Serializer::read(json["restitution_combine"], m_restitution_combine);
        }
        if (json.contains("restitution_threshold")) {
            Serializer::read(json["restitution_threshold"], m_restitution_threshold);
        }
        if (json.contains("rolling_friction")) {
            Serializer::read(json["rolling_friction"], m_rolling_friction);
        }
        m_meta.source_path = absolute_source_path;
        return true;
    }

    void PhysicsMaterialAsset::unloadRuntime() {
    }

    Bool PhysicsMaterialAsset::saveToSource(const String& absolute_path) const {
        std::ofstream file(absolute_path.c_str());
        if (!file.is_open()) {
            return false;
        }
        Json json;
        json["friction"] = Serializer::write(m_friction);
        json["restitution"] = Serializer::write(m_restitution);
        json["friction_combine"] = Serializer::write(m_friction_combine);
        json["restitution_combine"] = Serializer::write(m_restitution_combine);
        json["restitution_threshold"] = Serializer::write(m_restitution_threshold);
        json["rolling_friction"] = Serializer::write(m_rolling_friction);
        file << json.dump(4);
        file.flush();
        return true;
    }

} // dodoe
