// do@Redlive

#include "plugin_dependency_resolver.h"

#include <charconv>
#include <stdexcept>

namespace dodoe {

    PluginVersion PluginVersion::Parse(StringView text) {
        PluginVersion version;
        for (Size_t index = 0; index < version.m_parts.size(); ++index) {
            const auto end = text.data() + text.size();
            const auto [next, error] = std::from_chars(text.data(), end, version.m_parts[index]);
            const Bool last = index + 1 == version.m_parts.size();
            if (error != std::errc{} || (last ? next != end : next == end || *next != '.')) {
                throw std::runtime_error("Expected version x.y.z");
            }
            if (!last) text.remove_prefix(next - text.data() + 1);
        }
        return version;
    }

    Bool PluginVersion::matches(StringView requirement) const {
        if (requirement == "*") return true;
        if (requirement.starts_with(">=")) return m_parts >= Parse(requirement.substr(2)).m_parts;
        return m_parts == Parse(requirement).m_parts;
    }

    DynamicArray<String> PluginDependencyResolver::resolve() {
        m_states.clear();
        m_order.clear();
        for (auto& [id, entry] : m_entries) {
            if (entry.valid && entry.enabled) visit(entry);
        }
        return std::move(m_order);
    }

    Bool PluginDependencyResolver::visit(PluginStatus& entry) {
        const auto& id = entry.descriptor.id;
        const auto [state, inserted] = m_states.try_emplace(id, VisitState::Visiting);
        if (!inserted) {
            if (state->second == VisitState::Visiting) entry.error = "Dependency cycle at " + id;
            return state->second == VisitState::Ready;
        }

        entry.error.clear();
        for (const auto& [dependency, range] : entry.descriptor.dependencies) {
            if (!checkDependency(entry, dependency, range)) {
                state->second = VisitState::Failed;
                return false;
            }
        }
        state->second = VisitState::Ready;
        m_order.push_back(id);
        return true;
    }

    Bool PluginDependencyResolver::checkDependency(PluginStatus& entry, const String& id, const String& range) {
        auto found = m_entries.find(id);
        if (found == m_entries.end()) {
            entry.error = "Missing dependency: " + id;
        } else if (!found->second.valid || !found->second.enabled) {
            entry.error = "Enable dependency first: " + id;
        } else if (!PluginVersion::Parse(found->second.descriptor.version).matches(range)) {
            entry.error = "Requires " + id + " " + range;
        } else if (!visit(found->second) && entry.error.empty()) {
            entry.error = "Unavailable dependency: " + id;
        }
        return entry.error.empty();
    }

} // dodoe
