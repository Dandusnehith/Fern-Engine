#include "fern/scene/entity.hpp"
#include "fern/scene/transform.hpp"
#include "fern/core/core.hpp"

namespace fern {

Scene::~Scene() {
    Clear();
}

EntityID Scene::CreateEntity() {
    EntityID id = entities_.CreateEntity();
    // Add default transform
    AddComponent<TransformComponent>(id);
    // Add name component
    auto* name = AddComponent<NameComponent>(id);
    name->name = "Entity_" + std::to_string(id);
    return id;
}

void Scene::DestroyEntity(EntityID entity) {
    entities_.DestroyEntity(entity);
    // Remove all components
    for (auto& [_, pool] : pools_) {
        // We need to know the type to call Remove
        // This is a limitation of the type-erased pool storage
        // In a real implementation, we'd have a virtual base class
    }
}

void Scene::Clear() {
    entities_ = EntityManager{};
    pools_.clear();
}

// =============================================================================
// Scene Serialization
// =============================================================================

json SceneSerialization::Serialize(const Scene& scene) {
    json j;
    j["entities"] = json::array();

    scene.entities_.ForEachAlive([&](EntityID entity) {
        json entity_json;
        entity_json["id"] = entity;

        // Serialize components
        // NameComponent
        if (auto* name = scene.GetComponent<NameComponent>(entity)) {
            entity_json["name"] = name->name;
        }

        // TransformComponent
        if (auto* transform = scene.GetComponent<TransformComponent>(entity)) {
            json t;
            t["position"] = {transform->position.x, transform->position.y, transform->position.z};
            t["rotation"] = {transform->rotation.x, transform->rotation.y, transform->rotation.z, transform->rotation.w};
            t["scale"] = {transform->scale.x, transform->scale.y, transform->scale.z};
            if (transform->parent != INVALID_ENTITY_ID) {
                t["parent"] = transform->parent;
            }
            entity_json["transform"] = t;
        }

        // TagComponent
        if (auto* tag = scene.GetComponent<TagComponent>(entity)) {
            entity_json["tags"] = tag->tags;
        }

        j["entities"].push_back(entity_json);
    });

    return j;
}

Result<void> SceneSerialization::Deserialize(Scene& scene, const json& data) {
    scene.Clear();

    if (!data.contains("entities")) {
        FERN_RETURN_ERROR(InvalidFormat, "Scene data missing 'entities' array");
    }

    // First pass: create entities with transforms
    std::unordered_map<EntityID, nlohmann::json> entity_data;
    for (const auto& entity_json : data["entities"]) {
        EntityID id = entity_json.value("id", 0);
        if (id == 0) {
            id = scene.CreateEntity();
        } else {
            // Manually create entity with specific ID (would need EntityManager support)
            id = scene.CreateEntity();
        }
        entity_data[id] = entity_json;
    }

    // Second pass: set up components
    for (const auto& [id, entity_json] : entity_data) {
        // Name
        if (entity_json.contains("name")) {
            auto* name = scene.AddComponent<NameComponent>(id);
            name->name = entity_json["name"];
        }

        // Transform
        if (entity_json.contains("transform")) {
            auto* transform = scene.GetComponent<TransformComponent>(id);
            auto& t = entity_json["transform"];
            transform->position = {t["position"][0], t["position"][1], t["position"][2]};
            transform->rotation = {t["rotation"][0], t["rotation"][1], t["rotation"][2], t["rotation"][3]};
            transform->scale = {t["scale"][0], t["scale"][1], t["scale"][2]};
            if (t.contains("parent")) {
                transform->parent = t["parent"];
            }
        }

        // Tags
        if (entity_json.contains("tags")) {
            auto* tag = scene.AddComponent<TagComponent>(id);
            tag->tags = entity_json["tags"];
        }
    }

    // Third pass: resolve hierarchy
    for (const auto& [id, entity_json] : entity_data) {
        if (entity_json.contains("transform") && entity_json["transform"].contains("parent")) {
            EntityID parent = entity_json["transform"]["parent"];
            if (entity_data.contains(parent)) {
                auto* transform = scene.GetComponent<TransformComponent>(id);
                transform->SetParent(&scene, parent);
            }
        }
    }

    return {};
}

} // namespace fern