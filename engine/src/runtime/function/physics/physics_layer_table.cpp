// do@Redlive

#include "physics_layer_table.h"

namespace dodoe {

    PhysicsLayerTable::PhysicsLayerTable() {
        reset();
    }

    PhysicsLayerTable& PhysicsLayerTable::Self() {
        static PhysicsLayerTable instance;
        return instance;
    }

    void PhysicsLayerTable::reset() {
        for (Int32 i = 0; i < 32; ++i) {
            m_names[i] = String(("Layer " + std::to_string(i)).c_str());
            m_masks[i] = 0xFFFFFFFFu;
        }
    }

    void PhysicsLayerTable::setLayerName(const Int32 layer, const String& name) {
        if (layer < 0 || layer >= 32) {
            return;
        }
        m_names[layer] = name;
    }

    const String& PhysicsLayerTable::getLayerName(const Int32 layer) const {
        static const String s_empty{};
        if (layer < 0 || layer >= 32) {
            return s_empty;
        }
        return m_names[layer];
    }

    void PhysicsLayerTable::setLayerCollision(const Int32 layer_a, const Int32 layer_b, const Bool collide) {
        if (layer_a < 0 || layer_a >= 32 || layer_b < 0 || layer_b >= 32) {
            return;
        }
        if (collide) {
            m_masks[layer_a] |= (1u << layer_b);
            m_masks[layer_b] |= (1u << layer_a);
        } else {
            m_masks[layer_a] &= ~(1u << layer_b);
            m_masks[layer_b] &= ~(1u << layer_a);
        }
    }

    Bool PhysicsLayerTable::getLayerCollision(const Int32 layer_a, const Int32 layer_b) const {
        if (layer_a < 0 || layer_a >= 32 || layer_b < 0 || layer_b >= 32) {
            return true;
        }
        return (m_masks[layer_a] & (1u << layer_b)) != 0;
    }

    UInt32 PhysicsLayerTable::getCollisionMask(const UInt32 layer_bits) const {
        if (layer_bits == 0) {
            return 0xFFFFFFFFu;
        }
        UInt32 mask = 0;
        for (Int32 i = 0; i < 32; ++i) {
            if ((layer_bits & (1u << i)) != 0) {
                mask |= m_masks[i];
            }
        }
        return mask;
    }

    Bool PhysicsLayerTable::loadFromJson(const String& absolute_path) {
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
        reset();
        if (json.contains("layers") && json["layers"].is_array()) {
            const Size_t count = (std::min)(json["layers"].size(), static_cast<Size_t>(32));
            for (Size_t i = 0; i < count; ++i) {
                m_names[i] = json["layers"][i].get<String>();
            }
        }
        if (json.contains("masks") && json["masks"].is_array()) {
            const Size_t count = (std::min)(json["masks"].size(), static_cast<Size_t>(32));
            for (Size_t i = 0; i < count; ++i) {
                m_masks[i] = json["masks"][i].get<UInt32>();
            }
        }
        return true;
    }

    Bool PhysicsLayerTable::saveToJson(const String& absolute_path) const {
        std::ofstream file(absolute_path.c_str());
        if (!file.is_open()) {
            return false;
        }
        Json json;
        Json layers = Json::array();
        Json masks = Json::array();
        for (Int32 i = 0; i < 32; ++i) {
            layers.push_back(m_names[i]);
            masks.push_back(m_masks[i]);
        }
        json["layers"] = layers;
        json["masks"] = masks;
        file << json.dump(4);
        file.flush();
        return true;
    }

} // dodoe
