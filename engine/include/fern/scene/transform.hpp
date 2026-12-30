#pragma once

// Fern Engine - Transform Component

#include "fern/core/core.hpp"
#include "fern/scene/component.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

// Forward declaration
namespace fern {
class Scene;

// =============================================================================
// Transform Component
// =============================================================================

struct TransformComponent : Component {
    glm::vec3 position = {0, 0, 0};
    glm::quat rotation = {1, 0, 0, 0};
    glm::vec3 scale = {1, 1, 1};

    // Cached matrices
    mutable glm::mat4 local_matrix = glm::mat4(1.0f);
    mutable glm::mat4 world_matrix = glm::mat4(1.0f);
    mutable bool dirty = true;
    mutable bool world_dirty = true;

    // Parent in hierarchy
    EntityID parent = INVALID_ENTITY_ID;
    std::vector<EntityID> children;

    // Local transform manipulation
    void SetPosition(const glm::vec3& pos);
    void SetRotation(const glm::quat& rot);
    void SetEulerAngles(f32 pitch, f32 yaw, f32 roll);
    void SetScale(const glm::vec3& s);
    void SetScale(f32 s);
    void Translate(const glm::vec3& offset);
    void TranslateLocal(const glm::vec3& offset);
    void Rotate(const glm::quat& rot);
    void RotateLocal(const glm::quat& rot);
    void ScaleBy(const glm::vec3& factor);

    // Direction vectors
    glm::vec3 Forward() const;
    glm::vec3 Right() const;
    glm::vec3 Up() const;

    // Matrix access
    const glm::mat4& GetLocalMatrix() const;
    const glm::mat4& GetWorldMatrix(fern::Scene* scene) const;

    // World position/rotation/scale (requires scene for hierarchy)
    glm::vec3 GetWorldPosition(fern::Scene* scene) const;
    glm::quat GetWorldRotation(fern::Scene* scene) const;
    glm::vec3 GetWorldScale(fern::Scene* scene) const;

    // Hierarchy
    void SetParent(fern::Scene* scene, EntityID new_parent);
    void RemoveParent(fern::Scene* scene);

    // Helpers
    void LookAt(const glm::vec3& target, const glm::vec3& up = {0, 1, 0});

private:
    void MarkDirty();
    void MarkWorldDirty();

    // Helper to get scene from entity (stored externally)
    static fern::Scene* GetSceneFromEntity(EntityID);
};

// =============================================================================
// Transform System (updates world matrices)
// =============================================================================

class TransformSystem {
public:
    static void Update(fern::Scene& scene);

private:
    static void UpdateHierarchy(fern::Scene& scene, EntityID entity, const glm::mat4& parent_matrix);
};

} // namespace fern