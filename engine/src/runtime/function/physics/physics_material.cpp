// do@Redlive

#include "physics_material.h"

#include "runtime/core/meta/serializer/serializer.h"
#include "runtime/resource/asset/types/physics_material_asset.h"

namespace dodoe {

    namespace {

        UnorderedMap<InstanceID, Scope<PhysicsMaterial>> s_physics_material_cache{};

    } // namespace

    Bool PhysicsMaterial::loadFromJson(const String& absolute_path) {
        std::ifstream file(absolute_path.c_str());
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
            Int32 value = static_cast<Int32>(m_friction_combine);
            Serializer::read(json["friction_combine"], value);
            m_friction_combine = static_cast<CombineMode>(value);
        }
        if (json.contains("restitution_combine")) {
            Int32 value = static_cast<Int32>(m_restitution_combine);
            Serializer::read(json["restitution_combine"], value);
            m_restitution_combine = static_cast<CombineMode>(value);
        }
        if (json.contains("restitution_threshold")) {
            Serializer::read(json["restitution_threshold"], m_restitution_threshold);
        }
        if (json.contains("rolling_friction")) {
            Serializer::read(json["rolling_friction"], m_rolling_friction);
        }
        return true;
    }

    Bool PhysicsMaterial::saveToJson(const String& absolute_path) const {
        std::ofstream file(absolute_path.c_str());
        if (!file.is_open()) {
            return false;
        }
        Json json;
        json["friction"] = Serializer::write(m_friction);
        json["restitution"] = Serializer::write(m_restitution);
        json["friction_combine"] = Serializer::write(static_cast<Int32>(m_friction_combine));
        json["restitution_combine"] = Serializer::write(static_cast<Int32>(m_restitution_combine));
        json["restitution_threshold"] = Serializer::write(m_restitution_threshold);
        json["rolling_friction"] = Serializer::write(m_rolling_friction);
        file << json.dump(4);
        file.flush();
        return true;
    }

    PhysicsMaterial* PhysicsMaterial::Create(const ObjectID& id, const PhysicsMaterialAsset& asset) {
        if (!id.isValid()) {
            return nullptr;
        }
        auto material = create_scope<PhysicsMaterial>(id);
        PhysicsMaterial* raw = material.get();
        raw->setFriction(asset.getFriction());
        raw->setRestitution(asset.getRestitution());
        raw->setFrictionCombine(static_cast<CombineMode>(asset.getFrictionCombine()));
        raw->setRestitutionCombine(static_cast<CombineMode>(asset.getRestitutionCombine()));
        raw->setRestitutionThreshold(asset.getRestitutionThreshold());
        raw->setRollingFriction(asset.getRollingFriction());
        raw->setName(asset.getName());
        const InstanceID instance_id = raw->getInstanceID();
        s_physics_material_cache.emplace(instance_id, std::move(material));
        return raw;
    }

    void PhysicsMaterial::Shutdown() {
        s_physics_material_cache.clear();
    }

} // dodoe
