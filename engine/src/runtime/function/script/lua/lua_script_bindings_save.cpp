// do@Redlive
#include "lua_script_bindings.h"

#if defined(DODOE_LUA_ENABLED)
#include "runtime/core/project/save_store.h"

#include <charconv>
#include <cmath>
#include <limits>
#include <unordered_set>

namespace dodoe {
    namespace {
        using Status = SaveStore::Status;

        // Preserve sparse integer keys (including zero) alongside string keys.
        // A leading '#' on a string key is escaped as '##'.
        struct TableEncoder {
            size_t remaining = SaveStore::MaxBytes;
            std::unordered_set<const void*> parents;

            void consume(size_t size) {
                if (size > remaining) throw Status::TooLarge;
                remaining -= size;
            }

            Json encode(lua_State* state, int index, int depth = 0) {
                if (depth > SaveStore::MaxDepth || !lua_checkstack(state, 3)) throw Status::InvalidData;
                consume(1);
                switch (lua_type(state, index)) {
                case LUA_TBOOLEAN: return lua_toboolean(state, index) != 0;
                case LUA_TNUMBER:
                    if (lua_isinteger(state, index)) return lua_tointeger(state, index);
                    if (!std::isfinite(lua_tonumber(state, index))) throw Status::InvalidData;
                    return lua_tonumber(state, index);
                case LUA_TSTRING: {
                    size_t len;
                    const char* text = lua_tolstring(state, index, &len);
                    consume(len);
                    return std::string(text, len);
                }
                case LUA_TTABLE: break;
                default: throw Status::InvalidData;
                }

                const auto* identity = lua_topointer(state, index);
                if (!parents.insert(identity).second) throw Status::InvalidData;
                Json result = Json::object();
                const int table = lua_absindex(state, index);
                lua_pushnil(state);
                while (lua_next(state, table)) {
                    std::string key;
                    if (lua_isinteger(state, -2)) {
                        key = "#" + std::to_string(lua_tointeger(state, -2));
                    } else if (lua_type(state, -2) == LUA_TSTRING) {
                        size_t len;
                        const char* text = lua_tolstring(state, -2, &len);
                        if (len > remaining) throw Status::TooLarge;
                        if (len && text[0] == '#') key = "#";
                        key.append(text, len);
                    } else {
                        throw Status::InvalidData;
                    }
                    consume(key.size() + 3);
                    result[key] = encode(state, -1, depth + 1);
                    lua_pop(state, 1);
                }
                parents.erase(identity);
                return result;
            }
        };

        sol::object decode(sol::state_view lua, const Json& value) {
            if (value.is_boolean()) return sol::make_object(lua, value.get<bool>());
            if (value.is_number_unsigned() &&
                value.get<uint64_t>() > static_cast<uint64_t>(std::numeric_limits<lua_Integer>::max())) throw Status::Corrupt;
            if (value.is_number_integer()) return sol::make_object(lua, value.get<lua_Integer>());
            if (value.is_number_float()) return sol::make_object(lua, value.get<double>());
            if (value.is_string()) return sol::make_object(lua, value.get<std::string>());
            if (!value.is_object() && !value.is_array()) throw Status::Corrupt;
            auto table = lua.create_table();
            int index = 1;
            for (auto it = value.begin(); it != value.end(); ++it) {
                auto child = decode(lua, it.value());
                if (value.is_array()) {
                    table.raw_set(index++, child);
                    continue;
                }
                const auto& key = it.key();
                if (key.empty() || key[0] != '#') {
                    table.raw_set(key, child);
                } else if (key.size() > 1 && key[1] == '#') {
                    table.raw_set(key.substr(1), child);
                } else {
                    lua_Integer number;
                    const auto end = key.data() + key.size();
                    auto parsed = std::from_chars(key.data() + 1, end, number);
                    if (parsed.ec != std::errc{} || parsed.ptr != end || "#" + std::to_string(number) != key)
                        throw Status::Corrupt;
                    table.raw_set(number, child);
                }
            }
            return sol::make_object(lua, table);
        }

        auto result(Status status) {
            return std::make_tuple(status == Status::Ok, SaveStore::Message(status));
        }
    }

    void LuaScriptBindings::registerSaveBindings(sol::state_view lua, sol::table dodoe_api) {
        auto save = lua.new_usertype<SaveStore>("SaveStore", sol::no_constructor);
        dodoe_api.set_function("getSaveStore", [lua]() -> sol::object {
            auto store = SaveStore::ForActiveProject();
            if (!store.isValid()) return sol::make_object(lua, sol::lua_nil);
            return sol::make_object(lua, std::move(store));
        });
        save.set_function("isValid", &SaveStore::isValid);
        save.set_function("writeSlot", [](const SaveStore& store, const std::string& slot, sol::object value) {
            if (!value.valid()) return result(Status::InvalidData);
            auto* state = value.lua_state();
            const int top = lua_gettop(state);
            try {
                value.push();
                auto data = TableEncoder{}.encode(state, -1);
                lua_settop(state, top);
                return result(store.writeSlot(slot, data));
            } catch (Status status) {
                lua_settop(state, top);
                return result(status);
            }
        });
        save.set_function("readSlot", [lua](const SaveStore& store, const std::string& slot, sol::optional<bool> backup) {
            Json data;
            auto status = store.readSlot(slot, data, backup.value_or(false));
            if (status == Status::Ok) {
                try {
                    return std::make_tuple(decode(lua, data), SaveStore::Message(status));
                } catch (Status error) {
                    status = error;
                }
            }
            return std::make_tuple(sol::make_object(lua, sol::lua_nil), SaveStore::Message(status));
        });
        save.set_function("exists", [](const SaveStore& store, const std::string& slot) {
            return result(store.exists(slot));
        });
        save.set_function("deleteSlot", [](const SaveStore& store, const std::string& slot) {
            return result(store.deleteSlot(slot));
        });
    }
} // namespace dodoe
#endif
