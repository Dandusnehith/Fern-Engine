#pragma once

// Fern Engine - Entity/Component System

#include "fern/core/core.hpp"
#include "fern/scene/component.hpp"
#include "fern/scene/transform.hpp"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <typeindex>
#include <memory>
#include <functional>
#include <nlohmann/json.hpp>

namespace fern {

using json = nlohmann::json;

// =============================================================================
// Component Pool
// =============================================================================

template<typename T>
class ComponentPool {
public:
    using ComponentType = T;

    ComponentPool() = default;

    template<typename... Args>
    T* Add(EntityID entity, Args&&... args) {
        auto it = entity_to_index_.find(entity);
        if (it != entity_to_index_.end()) {
            return &components_[it->second];
        }

        usize index = components_.size();
        components_.emplace_back(std::forward<Args>(args)...);
        components_.back().entity = entity;
        entity_to_index_[entity] = index;
        return &components_.back();
    }

    void Remove(EntityID entity) {
        auto it = entity_to_index_.find(entity);
        if (it == entity_to_index_.end()) return;

        usize index = it->second;
        usize last = components_.size() - 1;

        if (index != last) {
            components_[index] = std::move(components_[last]);
            entity_to_index_[components_[index].entity] = index;
        }

        components_.pop_back();
        entity_to_index_.erase(it);
    }

    T* Get(EntityID entity) {
        auto it = entity_to_index_.find(entity);
        return it != entity_to_index_.end() ? &components_[it->second] : nullptr;
    }

    const T* Get(EntityID entity) const {
        auto it = entity_to_index_.find(entity);
        return it != entity_to_index_.end() ? &components_[it->second] : nullptr;
    }

    bool Has(EntityID entity) const {
        return entity_to_index_.contains(entity);
    }

    std::vector<T>& GetAll() { return components_; }
    const std::vector<T>& GetAll() const { return components_; }
    usize Size() const { return components_.size(); }
    void Clear() { components_.clear(); entity_to_index_.clear(); }

    // Iterate all components
    template<typename Func>
    void ForEach(Func&& func) {
        for (auto& comp : components_) {
            if (comp.enabled) func(comp);
        }
    }

    template<typename Func>
    void ForEach(Func&& func) const {
        for (const auto& comp : components_) {
            if (comp.enabled) func(comp);
        }
    }

private:
    std::vector<T> components_;
    std::unordered_map<EntityID, usize> entity_to_index_;
};

// =============================================================================
// Entity Manager
// =============================================================================

class EntityManager {
public:
    EntityManager() = default;

    EntityID CreateEntity() {
        EntityID id = next_id_++;
        alive_.insert(id);
        return id;
    }

    void DestroyEntity(EntityID entity) {
        alive_.erase(entity);
        // Components will be cleaned up by Scene
    }

    bool IsAlive(EntityID entity) const {
        return alive_.contains(entity);
    }

    usize GetAliveCount() const { return alive_.size(); }

    // Iterate all alive entities
    template<typename Func>
    void ForEachAlive(Func&& func) const {
        for (EntityID id : alive_) {
            func(id);
        }
    }

private:
    EntityID next_id_ = 1;
    std::unordered_set<EntityID> alive_;
};

// =============================================================================
// Scene
// =============================================================================

class Scene {
public:
    Scene() = default;
    ~Scene();

    // Entity management
    EntityID CreateEntity();
    void DestroyEntity(EntityID entity);
    bool IsAlive(EntityID entity) const { return entities_.IsAlive(entity); }

    // Component management
    template<typename T, typename... Args>
    T* AddComponent(EntityID entity, Args&&... args) {
        auto& pool = GetOrCreatePool<T>();
        return pool.Add(entity, std::forward<Args>(args)...);
    }

    template<typename T>
    void RemoveComponent(EntityID entity) {
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it != pools_.end()) {
            static_cast<ComponentPool<T>*>(it->second.get())->Remove(entity);
        }
    }

    template<typename T>
    T* GetComponent(EntityID entity) {
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it != pools_.end()) {
            return static_cast<ComponentPool<T>*>(it->second.get())->Get(entity);
        }
        return nullptr;
    }

    template<typename T>
    const T* GetComponent(EntityID entity) const {
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it != pools_.end()) {
            return static_cast<ComponentPool<T>*>(it->second.get())->Get(entity);
        }
        return nullptr;
    }

    template<typename T>
    bool HasComponent(EntityID entity) const {
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it != pools_.end()) {
            return static_cast<ComponentPool<T>*>(it->second.get())->Has(entity);
        }
        return false;
    }

    // Query entities with component(s)
    template<typename T>
    std::vector<EntityID> GetEntitiesWith() const {
        std::vector<EntityID> result;
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it != pools_.end()) {
            const auto& pool = *static_cast<const ComponentPool<T>*>(it->second.get());
            for (const auto& comp : pool.GetAll()) {
                if (comp.enabled && entities_.IsAlive(comp.entity)) {
                    result.push_back(comp.entity);
                }
            }
        }
        return result;
    }

    template<typename T, typename U>
    std::vector<EntityID> GetEntitiesWith() const {
        std::vector<EntityID> result;
        auto it1 = pools_.find(std::type_index(typeid(T)));
        auto it2 = pools_.find(std::type_index(typeid(U)));
        if (it1 != pools_.end() && it2 != pools_.end()) {
            const auto& pool1 = *static_cast<const ComponentPool<T>*>(it1->second.get());
            const auto& pool2 = *static_cast<const ComponentPool<U>*>(it2->second.get());
            // Iterate smaller pool
            if (pool1.GetAll().size() < pool2.GetAll().size()) {
                for (const auto& comp : pool1.GetAll()) {
                    if (comp.enabled && entities_.IsAlive(comp.entity) && pool2.Has(comp.entity)) {
                        result.push_back(comp.entity);
                    }
                }
            } else {
                for (const auto& comp : pool2.GetAll()) {
                    if (comp.enabled && entities_.IsAlive(comp.entity) && pool1.Has(comp.entity)) {
                        result.push_back(comp.entity);
                    }
                }
            }
        }
        return result;
    }

    // Iterate components
    template<typename T, typename Func>
    void ForEach(Func&& func) {
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it != pools_.end()) {
            static_cast<ComponentPool<T>*>(it->second.get())->ForEach(std::forward<Func>(func));
        }
    }

    template<typename T, typename U, typename Func>
    void ForEach(Func&& func) {
        auto it1 = pools_.find(std::type_index(typeid(T)));
        auto it2 = pools_.find(std::type_index(typeid(U)));
        if (it1 != pools_.end() && it2 != pools_.end()) {
            auto& pool1 = *static_cast<ComponentPool<T>*>(it1->second.get());
            auto& pool2 = *static_cast<ComponentPool<U>*>(it2->second.get());
            for (auto& comp1 : pool1.GetAll()) {
                if (!comp1.enabled || !entities_.IsAlive(comp1.entity)) continue;
                if (auto* comp2 = pool2.Get(comp1.entity)) {
                    if (comp2->enabled) func(comp1, *comp2);
                }
            }
        }
    }

    // Clear all
    void Clear();

    // Allow SceneSerialization to access private members
    friend struct SceneSerialization;

private:
    EntityManager entities_;
    std::unordered_map<std::type_index, std::unique_ptr<void, void(*)(void*)>> pools_;

    template<typename T>
    ComponentPool<T>& GetOrCreatePool() {
        std::type_index ti(typeid(T));
        auto it = pools_.find(ti);
        if (it != pools_.end()) {
            return *static_cast<ComponentPool<T>*>(it->second.get());
        }

        auto pool = std::make_unique<ComponentPool<T>>();
        auto* ptr = pool.get();
        pools_.emplace(ti, std::unique_ptr<void, void(*)(void*)>(ptr, [](void* p) { delete static_cast<ComponentPool<T>*>(p); }));
        return *ptr;
    }
};

// =============================================================================
// Common Components
// =============================================================================

struct NameComponent : Component {
    std::string name;
};

struct TagComponent : Component {
    std::vector<std::string> tags;

    bool HasTag(std::string_view tag) const {
        return std::ranges::any_of(tags, [&](const std::string& t) { return t == tag; });
    }
    void AddTag(std::string_view tag) {
        if (!HasTag(tag)) tags.push_back(std::string(tag));
    }
    void RemoveTag(std::string_view tag) {
        tags.erase(std::remove_if(tags.begin(), tags.end(),
            [&](const std::string& t) { return t == tag; }), tags.end());
    }
};

// =============================================================================
// Scene Serialization
// =============================================================================

struct SceneSerialization {
    static json Serialize(const Scene& scene);
    static Result<void> Deserialize(Scene& scene, const json& data);
};

} // namespace fern