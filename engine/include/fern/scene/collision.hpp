#pragma once

// Fern Engine - Collision System

#include "fern/core/core.hpp"
#include "fern/scene/transform.hpp"
#include "fern/render/renderer.hpp"
#include <vector>
#include <functional>

namespace fern {

// =============================================================================
// Collision Shapes
// =============================================================================

enum class CollisionShapeType : u8 {
    None = 0,
    Sphere,
    Box,
    Capsule,
    Cylinder,
    ConvexHull,
    TriangleMesh
};

struct CollisionShape {
    CollisionShapeType type = CollisionShapeType::None;
    glm::vec3 center = {0, 0, 0};    // Local offset
    glm::quat rotation = {1, 0, 0, 0}; // Local rotation

    // Sphere
    f32 radius = 1.0f;

    // Box
    glm::vec3 half_extents = {0.5f, 0.5f, 0.5f};

    // Capsule (vertical)
    f32 capsule_radius = 0.5f;
    f32 capsule_height = 1.0f; // Total height including hemispheres

    // Cylinder
    f32 cylinder_radius = 0.5f;
    f32 cylinder_height = 1.0f;

    // Convex hull / triangle mesh (indices into physics mesh data)
    u32 mesh_index = 0;

    // Common
    bool trigger = false; // If true, generates events but doesn't block
    u32 collision_layer = 1; // Bitmask for collision filtering
    u32 collision_mask = 0xFFFFFFFF; // What layers this collides with
};

// =============================================================================
// Collider Component
// =============================================================================

struct ColliderComponent : Component {
    std::vector<CollisionShape> shapes;

    // Runtime data (filled by collision system)
    mutable std::vector<CollisionShape> world_shapes;

    void AddSphere(f32 radius, const glm::vec3& center = {0, 0, 0}) {
        CollisionShape s;
        s.type = CollisionShapeType::Sphere;
        s.radius = radius;
        s.center = center;
        shapes.push_back(s);
    }

    void AddBox(const glm::vec3& half_extents, const glm::vec3& center = {0, 0, 0}) {
        CollisionShape s;
        s.type = CollisionShapeType::Box;
        s.half_extents = half_extents;
        s.center = center;
        shapes.push_back(s);
    }

    void AddCapsule(f32 radius, f32 height, const glm::vec3& center = {0, 0, 0}) {
        CollisionShape s;
        s.type = CollisionShapeType::Capsule;
        s.capsule_radius = radius;
        s.capsule_height = height;
        s.center = center;
        shapes.push_back(s);
    }

    void Clear() { shapes.clear(); }
};

// =============================================================================
// Rigid Body Component (simple kinematic for now)
// =============================================================================

struct RigidBodyComponent : Component {
    enum class Type : u8 {
        Static = 0,    // Never moves
        Kinematic,     // Moved by code, affects dynamic
        Dynamic        // Moved by physics
    } type = Type::Static;

    f32 mass = 1.0f;
    f32 friction = 0.6f;
    f32 restitution = 0.1f;
    f32 linear_damping = 0.1f;
    f32 angular_damping = 0.9f;

    glm::vec3 velocity = {0, 0, 0};
    glm::vec3 angular_velocity = {0, 0, 0};

    bool gravity_enabled = true;
    bool ccd_enabled = false; // Continuous collision detection

    // Forces
    void AddForce(const glm::vec3& force) { accumulated_force += force; }
    void AddImpulse(const glm::vec3& impulse) { velocity += impulse / mass; }
    void AddTorque(const glm::vec3& torque) { accumulated_torque += torque; }
    void SetVelocity(const glm::vec3& v) { velocity = v; }

    glm::vec3 accumulated_force = {0, 0, 0};
    glm::vec3 accumulated_torque = {0, 0, 0};

    void ClearForces() { accumulated_force = {0, 0, 0}; accumulated_torque = {0, 0, 0}; }
};

// =============================================================================
// Collision Result
// =============================================================================

struct ContactPoint {
    glm::vec3 point_a;     // On body A
    glm::vec3 point_b;     // On body B
    glm::vec3 normal;      // From A to B
    f32 penetration = 0.0f;
};

struct CollisionResult {
    EntityID entity_a = INVALID_ENTITY_ID;
    EntityID entity_b = INVALID_ENTITY_ID;
    std::vector<ContactPoint> contacts;
    bool is_trigger = false;

    glm::vec3 GetNormal() const {
        if (contacts.empty()) return {0, 1, 0};
        return contacts[0].normal;
    }

    f32 GetPenetration() const {
        if (contacts.empty()) return 0.0f;
        return contacts[0].penetration;
    }

    glm::vec3 GetContactPoint() const {
        if (contacts.empty()) return {0, 0, 0};
        return contacts[0].point_a;
    }
};

// =============================================================================
// Raycast
// =============================================================================

struct RaycastHit {
    EntityID entity = INVALID_ENTITY_ID;
    glm::vec3 point = {0, 0, 0};
    glm::vec3 normal = {0, 1, 0};
    f32 distance = 0.0f;
    u32 shape_index = 0;
    bool hit = false;
};

struct RaycastQuery {
    glm::vec3 origin;
    glm::vec3 direction; // Normalized
    f32 max_distance = FLT_MAX;
    u32 layer_mask = 0xFFFFFFFF;
    bool hit_triggers = false;
    std::function<bool(EntityID)> filter = nullptr;
};

// =============================================================================
// Collision System
// =============================================================================

class CollisionSystem {
public:
    CollisionSystem() = default;

    // Broad phase - returns pairs that might collide
    struct BroadPhasePair {
        EntityID a, b;
    };

    std::vector<BroadPhasePair> BroadPhase(fern::Scene& scene);

    // Narrow phase - precise collision detection
    std::vector<CollisionResult> NarrowPhase(fern::Scene& scene, const std::vector<BroadPhasePair>& pairs);

    // Full collision detection step
    void Step(fern::Scene& scene, f32 dt);

    // Raycast
    RaycastHit Raycast(fern::Scene& scene, const RaycastQuery& query);

    // Spatial query - find all colliders in radius
    std::vector<EntityID> QuerySphere(fern::Scene& scene, const glm::vec3& center, f32 radius, u32 layer_mask = 0xFFFFFFFF);

    // Swept test (for character movement)
    struct SweepResult {
        bool hit = false;
        f32 distance = 0.0f;
        glm::vec3 normal = {0, 1, 0};
        EntityID entity = INVALID_ENTITY_ID;
    };

    SweepResult SweepSphere(fern::Scene& scene, const glm::vec3& start, const glm::vec3& end, f32 radius, u32 layer_mask = 0xFFFFFFFF);
    SweepResult SweepBox(fern::Scene& scene, const glm::vec3& start, const glm::vec3& end, const glm::vec3& half_extents, const glm::quat& rotation, u32 layer_mask = 0xFFFFFFFF);

    // Debug drawing
    void DrawDebug(Renderer& renderer, fern::Scene& scene);

private:
    // Shape vs shape collision
    static bool TestSphereSphere(const CollisionShape& a, const CollisionShape& b, ContactPoint& out);
    static bool TestSphereBox(const CollisionShape& sphere, const CollisionShape& box, ContactPoint& out);
    static bool TestBoxBox(const CollisionShape& a, const CollisionShape& b, ContactPoint& out);
    static bool TestSphereCapsule(const CollisionShape& sphere, const CollisionShape& capsule, ContactPoint& out);
    static bool TestCapsuleCapsule(const CollisionShape& a, const CollisionShape& b, ContactPoint& out);

    // Get world transform for shape
    static CollisionShape GetWorldShape(const CollisionShape& local, const TransformComponent& transform);

    // Broad phase structures
    struct AABB {
        glm::vec3 min, max;
        EntityID entity;
        u32 shape_index;
    };

    std::vector<AABB> ComputeAABBs(fern::Scene& scene);
    static bool AABBOverlap(const AABB& a, const AABB& b);
};

} // namespace fern