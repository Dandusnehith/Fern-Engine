#include "fern/scene/transform.hpp"
#include "fern/scene/entity.hpp"
#include "fern/core/core.hpp"
#include <algorithm>

namespace fern {

// =============================================================================
// TransformComponent Implementation
// =============================================================================

void TransformComponent::SetPosition(const glm::vec3& pos) {
    position = pos;
    MarkDirty();
}

void TransformComponent::SetRotation(const glm::quat& rot) {
    rotation = rot;
    MarkDirty();
}

void TransformComponent::SetEulerAngles(f32 pitch, f32 yaw, f32 roll) {
    rotation = glm::quat(glm::radians(glm::vec3(pitch, yaw, roll)));
    MarkDirty();
}

void TransformComponent::SetScale(const glm::vec3& s) {
    scale = s;
    MarkDirty();
}

void TransformComponent::SetScale(f32 s) {
    SetScale({s, s, s});
}

void TransformComponent::Translate(const glm::vec3& offset) {
    position += offset;
    MarkDirty();
}

void TransformComponent::TranslateLocal(const glm::vec3& offset) {
    position += rotation * offset;
    MarkDirty();
}

void TransformComponent::Rotate(const glm::quat& rot) {
    rotation = rot * rotation;
    MarkDirty();
}

void TransformComponent::RotateLocal(const glm::quat& rot) {
    rotation = rotation * rot;
    MarkDirty();
}

void TransformComponent::ScaleBy(const glm::vec3& factor) {
    scale *= factor;
    MarkDirty();
}

// Direction vectors
glm::vec3 TransformComponent::Forward() const {
    return rotation * glm::vec3(0, 0, -1);
}

glm::vec3 TransformComponent::Right() const {
    return rotation * glm::vec3(1, 0, 0);
}

glm::vec3 TransformComponent::Up() const {
    return rotation * glm::vec3(0, 1, 0);
}

// Matrix access
const glm::mat4& TransformComponent::GetLocalMatrix() const {
    if (dirty) {
        local_matrix = glm::translate(glm::mat4(1), position) *
                      glm::mat4_cast(rotation) *
                      glm::scale(glm::mat4(1), scale);
        dirty = false;
    }
    return local_matrix;
}

const glm::mat4& TransformComponent::GetWorldMatrix(fern::Scene* scene) const {
    if (world_dirty) {
        if (parent != INVALID_ENTITY_ID && scene) {
            auto* parent_transform = scene->GetComponent<TransformComponent>(parent);
            if (parent_transform) {
                world_matrix = parent_transform->GetWorldMatrix(scene) * GetLocalMatrix();
            } else {
                world_matrix = GetLocalMatrix();
            }
        } else {
            world_matrix = GetLocalMatrix();
        }
        world_dirty = false;
    }
    return world_matrix;
}

// World position/rotation/scale (requires scene for hierarchy)
glm::vec3 TransformComponent::GetWorldPosition(fern::Scene* scene) const {
    return glm::vec3(GetWorldMatrix(scene)[3]);
}

glm::quat TransformComponent::GetWorldRotation(fern::Scene* scene) const {
    glm::mat4 m = GetWorldMatrix(scene);
    return glm::quat_cast(m);
}

glm::vec3 TransformComponent::GetWorldScale(fern::Scene* scene) const {
    glm::mat4 m = GetWorldMatrix(scene);
    return {glm::length(glm::vec3(m[0])), glm::length(glm::vec3(m[1])), glm::length(glm::vec3(m[2]))};
}

// Hierarchy
void TransformComponent::SetParent(fern::Scene* scene, EntityID new_parent) {
    if (parent != INVALID_ENTITY_ID && scene) {
        auto* old_parent = scene->GetComponent<TransformComponent>(parent);
        if (old_parent) {
            old_parent->children.erase(
                std::remove(old_parent->children.begin(), old_parent->children.end(), entity),
                old_parent->children.end()
            );
        }
    }
    parent = new_parent;
    if (new_parent != INVALID_ENTITY_ID && scene) {
        auto* new_parent_transform = scene->GetComponent<TransformComponent>(new_parent);
        if (new_parent_transform) {
            new_parent_transform->children.push_back(entity);
        }
    }
    MarkWorldDirty();
}

void TransformComponent::RemoveParent(fern::Scene* scene) {
    SetParent(scene, INVALID_ENTITY_ID);
}

// Helpers
void TransformComponent::LookAt(const glm::vec3& target, const glm::vec3& up) {
    glm::vec3 dir = glm::normalize(target - position);
    rotation = glm::quatLookAt(-dir, up);
    MarkDirty();
}

void TransformComponent::MarkDirty() {
    dirty = true;
    MarkWorldDirty();
}

void TransformComponent::MarkWorldDirty() {
    world_dirty = true;
    for (EntityID child : children) {
        if (auto* scene = GetSceneFromEntity(entity)) {
            if (auto* child_transform = scene->GetComponent<TransformComponent>(child)) {
                child_transform->MarkWorldDirty();
            }
        }
    }
}

// Helper to get scene from entity (stored externally)
fern::Scene* TransformComponent::GetSceneFromEntity(EntityID) {
    // This is set by the fern::Scene when adding the component
    return nullptr;
}

// =============================================================================
// Transform System Implementation
// =============================================================================

void TransformSystem::Update(fern::Scene& scene) {
    // Update world matrices for all transforms
    scene.ForEach<TransformComponent>([&](TransformComponent& transform) {
        transform.world_dirty = true;
    });

    // Process in hierarchy order (parents before children)
    std::vector<EntityID> roots;
    scene.ForEach<TransformComponent>([&](TransformComponent& transform) {
        if (transform.parent == INVALID_ENTITY_ID) {
            roots.push_back(transform.entity);
        }
    });

    for (EntityID root : roots) {
        UpdateHierarchy(scene, root, glm::mat4(1.0f));
    }
}

void TransformSystem::UpdateHierarchy(fern::Scene& scene, EntityID entity, const glm::mat4& parent_matrix) {
    auto* transform = scene.GetComponent<TransformComponent>(entity);
    if (!transform) return;

    transform->world_matrix = parent_matrix * transform->GetLocalMatrix();
    transform->world_dirty = false;

    for (EntityID child : transform->children) {
        UpdateHierarchy(scene, child, transform->world_matrix);
    }
}

} // namespace fern