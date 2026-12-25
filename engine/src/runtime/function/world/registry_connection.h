// do@Redlive

#pragma once

#include "dopch.h"

#include "registry.h"
#include "scene.h"

#include <functional>
#include <memory>

namespace dodoe {

	// Shared state between a Registry and the ComponentConnection handles registered on it.
	// The Registry only keeps a weak reference so a connection outliving its registry is detached
	// safely instead of touching freed entt signals.
	struct ComponentConnectionBinding {
		Registry* registry{ nullptr };
		std::function<void(Registry&, Entity)> callback{};
		entt::connection connection{};
		bool connected{ false };

		void disconnect() {
			if (connected) {
				connection.release();
				connected = false;
			}
			callback = nullptr;
			registry = nullptr;
		}

		void invoke(entt::registry&, const entt::entity entity) {
			if (connected && registry != nullptr && callback) {
				callback(*registry, CreateEntityByScene_Help(registry->scene_context, entity));
			}
		}
	};

	// Opaque handle to a component construct/destroy listener registered on a Registry.
	// Callbacks always receive (Registry&, Entity); the underlying entt types stay inside this wrapper.
	class DODOE_API ComponentConnection {
	public:
		using Callback = std::function<void(Registry&, Entity)>;

		ComponentConnection() = default;
		~ComponentConnection() { release(); }

		ComponentConnection(const ComponentConnection&) = delete;
		ComponentConnection& operator=(const ComponentConnection&) = delete;

		ComponentConnection(ComponentConnection&& other) noexcept
			: m_binding(std::move(other.m_binding)) {}

		ComponentConnection& operator=(ComponentConnection&& other) noexcept {
			if (this != &other) {
				release();
				m_binding = std::move(other.m_binding);
			}
			return *this;
		}

		void release() {
			if (m_binding) {
				m_binding->disconnect();
				m_binding.reset();
			}
		}

		[[nodiscard]] bool connected() const { return m_binding && m_binding->connected; }
		explicit operator bool() const { return connected(); }

	private:
		friend class Registry;

		template<typename Component, typename CallbackType>
		void bindConstruct(Registry& registry, CallbackType&& callback) {
			release();
			auto binding = std::make_shared<ComponentConnectionBinding>();
			binding->registry = &registry;
			binding->callback = std::forward<CallbackType>(callback);
			binding->connected = true;
			binding->connection = registry.raw().on_construct<Component>().connect<&ComponentConnectionBinding::invoke>(*binding);
			m_binding = std::move(binding);
			registry.trackConnection(m_binding);
		}

		template<typename Component, typename CallbackType>
		void bindDestroy(Registry& registry, CallbackType&& callback) {
			release();
			auto binding = std::make_shared<ComponentConnectionBinding>();
			binding->registry = &registry;
			binding->callback = std::forward<CallbackType>(callback);
			binding->connected = true;
			binding->connection = registry.raw().on_destroy<Component>().connect<&ComponentConnectionBinding::invoke>(*binding);
			m_binding = std::move(binding);
			registry.trackConnection(m_binding);
		}

		std::shared_ptr<ComponentConnectionBinding> m_binding{};
	};

	template<typename Component, typename Callback>
	ComponentConnection Registry::onConstruct(Callback&& callback) {
		ComponentConnection connection;
		connection.template bindConstruct<Component>(*this, std::forward<Callback>(callback));
		return connection;
	}

	template<typename Component, typename Callback>
	ComponentConnection Registry::onDestroy(Callback&& callback) {
		ComponentConnection connection;
		connection.template bindDestroy<Component>(*this, std::forward<Callback>(callback));
		return connection;
	}

} // dodoe
