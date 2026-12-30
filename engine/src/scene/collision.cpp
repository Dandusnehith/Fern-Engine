#include "fern/scene/collision.hpp"
#include "fern/scene/entity.hpp"
#include "fern/render/renderer.hpp"
#include "fern/core/core.hpp"
#include <algorithm>

namespace fern {

// =============================================================================
// Helper Functions
// =============================================================================

CollisionShape CollisionSystem::GetWorldShape(const CollisionShape& local, const TransformComponent& transform) {
    CollisionShape world = local;
    world.center = transform.GetWorldMatrix(nullptr) * glm::vec4(local.center, 1.0f);
    world.rotation = transform.GetWorldRotation(nullptr) * local.rotation;

    // Scale radii/extents
    auto scale = transform.GetWorldScale(nullptr);
    world.radius *= std::max({scale.x, scale.y, scale.z});
    world.half_extents *= scale;
    world.capsule_radius *= std::max(scale.x, scale.z);
    world.capsule_height *= scale.y;
    world.cylinder_radius *= std::max(scale.x, scale.z);
    world.cylinder_height *= scale.y;

    return world;
}

std::vector<CollisionSystem::AABB> CollisionSystem::ComputeAABBs(fern::Scene& scene) {
    std::vector<AABB> aabbs;

    scene.ForEach<TransformComponent, ColliderComponent>([&](TransformComponent& transform, ColliderComponent& collider) {
        for (u32 i = 0; i < collider.shapes.size(); ++i) {
            const auto& shape = collider.shapes[i];
            if (shape.type == CollisionShapeType::None) continue;

            CollisionShape ws = GetWorldShape(shape, transform);

            AABB aabb;
            aabb.entity = transform.entity;
            aabb.shape_index = i;

            switch (ws.type) {
                case CollisionShapeType::Sphere: {
                    f32 r = ws.radius;
                    aabb.min = ws.center - glm::vec3(r);
                    aabb.max = ws.center + glm::vec3(r);
                    break;
                }
                case CollisionShapeType::Box: {
                    // Rotate box - approximate with AABB
                    glm::vec3 extents = ws.half_extents;
                    // Simple approximation - could be tighter with OBB
                    aabb.min = ws.center - extents;
                    aabb.max = ws.center + extents;
                    break;
                }
                case CollisionShapeType::Capsule: {
                    f32 r = ws.capsule_radius;
                    f32 h = ws.capsule_height * 0.5f;
                    aabb.min = ws.center - glm::vec3(r, h + r, r);
                    aabb.max = ws.center + glm::vec3(r, h + r, r);
                    break;
                }
                default: {
                    aabb.min = ws.center - glm::vec3(1);
                    aabb.max = ws.center + glm::vec3(1);
                    break;
                }
            }

            aabbs.push_back(aabb);
        }
    });

    return aabbs;
}

bool CollisionSystem::AABBOverlap(const AABB& a, const AABB& b) {
    return a.min.x <= b.max.x && a.max.x >= b.min.x &&
           a.min.y <= b.max.y && a.max.y >= b.min.y &&
           a.min.z <= b.max.z && a.max.z >= b.min.z;
}

// =============================================================================
// Broad Phase
// =============================================================================

std::vector<CollisionSystem::BroadPhasePair> CollisionSystem::BroadPhase(fern::Scene& scene) {
    auto aabbs = ComputeAABBs(scene);
    std::vector<BroadPhasePair> pairs;

    // Simple O(n^2) for now - could use sweep and prune or spatial hash
    for (size_t i = 0; i < aabbs.size(); ++i) {
        for (size_t j = i + 1; j < aabbs.size(); ++j) {
            const auto& a = aabbs[i];
            const auto& b = aabbs[j];

            if (a.entity == b.entity) continue; // Same entity

            // Layer masking would be checked here

            if (AABBOverlap(a, b)) {
                pairs.push_back({a.entity, b.entity});
            }
        }
    }

    return pairs;
}

// =============================================================================
// Shape Collision Tests
// =============================================================================

bool CollisionSystem::TestSphereSphere(const CollisionShape& a, const CollisionShape& b, ContactPoint& out) {
    glm::vec3 diff = b.center - a.center;
    f32 dist_sq = glm::dot(diff, diff);
    f32 radius_sum = a.radius + b.radius;

    if (dist_sq >= radius_sum * radius_sum) return false;

    f32 dist = std::sqrt(dist_sq);
    if (dist < 0.0001f) {
        out.normal = {0, 1, 0};
        out.penetration = radius_sum;
        out.point_a = a.center;
        out.point_b = b.center;
    } else {
        out.normal = diff / dist;
        out.penetration = radius_sum - dist;
        out.point_a = a.center + out.normal * a.radius;
        out.point_b = b.center - out.normal * b.radius;
    }
    return true;
}

bool CollisionSystem::TestSphereBox(const CollisionShape& sphere, const CollisionShape& box, ContactPoint& out) {
    // Transform sphere to box local space
    glm::vec3 local_sphere = sphere.center - box.center;
    // Apply inverse rotation (simplified - assumes box rotation is identity for now)

    // Clamp to box extents
    glm::vec3 closest = glm::clamp(local_sphere, -box.half_extents, box.half_extents);
    glm::vec3 diff = local_sphere - closest;
    f32 dist_sq = glm::dot(diff, diff);

    if (dist_sq >= sphere.radius * sphere.radius) return false;

    f32 dist = std::sqrt(dist_sq);
    if (dist < 0.0001f) {
        // Sphere center inside box - push out along closest axis
        glm::vec3 penetration_vec = box.half_extents - glm::abs(local_sphere);
        int min_axis = 0;
        if (penetration_vec.y < penetration_vec.x) min_axis = 1;
        if (penetration_vec.z < penetration_vec[min_axis]) min_axis = 2;

        glm::vec3 normal = {0, 0, 0};
        normal[min_axis] = (local_sphere[min_axis] >= 0) ? 1.0f : -1.0f;
        out.normal = normal;
        out.penetration = penetration_vec[min_axis] + sphere.radius;
    } else {
        out.normal = diff / dist;
        out.penetration = sphere.radius - dist;
    }

    out.point_a = sphere.center - out.normal * sphere.radius;
    out.point_b = box.center + closest;
    return true;
}

bool CollisionSystem::TestBoxBox(const CollisionShape& a, const CollisionShape& b, ContactPoint& out) {
    // SAT test for AABBs (simplified - no rotation)
    glm::vec3 diff = b.center - a.center;
    glm::vec3 extents_sum = a.half_extents + b.half_extents;

    f32 overlap_x = extents_sum.x - std::abs(diff.x);
    f32 overlap_y = extents_sum.y - std::abs(diff.y);
    f32 overlap_z = extents_sum.z - std::abs(diff.z);

    if (overlap_x <= 0 || overlap_y <= 0 || overlap_z <= 0) return false;

    // Find minimum overlap axis
    if (overlap_x < overlap_y && overlap_x < overlap_z) {
        out.normal = {diff.x >= 0 ? -1.0f : 1.0f, 0, 0};
        out.penetration = overlap_x;
    } else if (overlap_y < overlap_z) {
        out.normal = {0, diff.y >= 0 ? -1.0f : 1.0f, 0};
        out.penetration = overlap_y;
    } else {
        out.normal = {0, 0, diff.z >= 0 ? -1.0f : 1.0f};
        out.penetration = overlap_z;
    }

    out.point_a = a.center - out.normal * a.half_extents;
    out.point_b = b.center + out.normal * b.half_extents;
    return true;
}

bool CollisionSystem::TestSphereCapsule(const CollisionShape& sphere, const CollisionShape& capsule, ContactPoint& out) {
    // Capsule: line segment from center - height/2 to center + height/2, radius
    f32 half_h = capsule.capsule_height * 0.5f;
    glm::vec3 dir = {0, 1, 0}; // Assuming vertical capsule
    glm::vec3 p1 = capsule.center - dir * half_h;
    glm::vec3 p2 = capsule.center + dir * half_h;

    // Closest point on segment to sphere center
    glm::vec3 diff = sphere.center - p1;
    f32 t = glm::dot(diff, dir) / (half_h * 2.0f);
    t = Clamp(t, 0.0f, 1.0f);
    glm::vec3 closest = p1 + dir * (half_h * 2.0f * t);

    glm::vec3 to_sphere = sphere.center - closest;
    f32 dist_sq = glm::dot(to_sphere, to_sphere);
    f32 radius_sum = sphere.radius + capsule.capsule_radius;

    if (dist_sq >= radius_sum * radius_sum) return false;

    f32 dist = std::sqrt(dist_sq);
    if (dist < 0.0001f) {
        out.normal = {0, 1, 0};
        out.penetration = radius_sum;
    } else {
        out.normal = to_sphere / dist;
        out.penetration = radius_sum - dist;
    }

    out.point_a = sphere.center - out.normal * sphere.radius;
    out.point_b = closest + out.normal * capsule.capsule_radius;
    return true;
}

bool CollisionSystem::TestCapsuleCapsule(const CollisionShape& a, const CollisionShape& b, ContactPoint& out) {
    // Simplified: treat as sphere-sphere at centers
    return TestSphereSphere(
        CollisionShape{CollisionShapeType::Sphere, a.center, {}, a.capsule_radius + a.capsule_height * 0.5f},
        CollisionShape{CollisionShapeType::Sphere, b.center, {}, b.capsule_radius + b.capsule_height * 0.5f},
        out
    );
}

// =============================================================================
// Narrow Phase
// =============================================================================

std::vector<CollisionResult> CollisionSystem::NarrowPhase(fern::Scene& scene, const std::vector<BroadPhasePair>& pairs) {
    std::vector<CollisionResult> results;

    for (const auto& pair : pairs) {
        auto* transform_a = scene.GetComponent<TransformComponent>(pair.a);
        auto* collider_a = scene.GetComponent<ColliderComponent>(pair.a);
        auto* transform_b = scene.GetComponent<TransformComponent>(pair.b);
        auto* collider_b = scene.GetComponent<ColliderComponent>(pair.b);

        if (!transform_a || !collider_a || !transform_b || !collider_b) continue;

        CollisionResult result;
        result.entity_a = pair.a;
        result.entity_b = pair.b;

        // Test all shape pairs
        for (u32 i = 0; i < collider_a->shapes.size(); ++i) {
            for (u32 j = 0; j < collider_b->shapes.size(); ++j) {
                const auto& sa = collider_a->shapes[i];
                const auto& sb = collider_b->shapes[j];

                CollisionShape wa = GetWorldShape(sa, *transform_a);
                CollisionShape wb = GetWorldShape(sb, *transform_b);

                ContactPoint contact{};
                bool hit = false;

                // Dispatch based on shape types (simplified - only sphere/box)
                if (wa.type == CollisionShapeType::Sphere && wb.type == CollisionShapeType::Sphere) {
                    hit = TestSphereSphere(wa, wb, contact);
                } else if (wa.type == CollisionShapeType::Sphere && wb.type == CollisionShapeType::Box) {
                    hit = TestSphereBox(wa, wb, contact);
                } else if (wa.type == CollisionShapeType::Box && wb.type == CollisionShapeType::Sphere) {
                    hit = TestSphereBox(wb, wa, contact);
                    contact.normal = -contact.normal;
                    std::swap(contact.point_a, contact.point_b);
                } else if (wa.type == CollisionShapeType::Box && wb.type == CollisionShapeType::Box) {
                    hit = TestBoxBox(wa, wb, contact);
                } else if (wa.type == CollisionShapeType::Sphere && wb.type == CollisionShapeType::Capsule) {
                    hit = TestSphereCapsule(wa, wb, contact);
                } else if (wa.type == CollisionShapeType::Capsule && wb.type == CollisionShapeType::Sphere) {
                    hit = TestSphereCapsule(wb, wa, contact);
                    contact.normal = -contact.normal;
                    std::swap(contact.point_a, contact.point_b);
                } else if (wa.type == CollisionShapeType::Capsule && wb.type == CollisionShapeType::Capsule) {
                    hit = TestCapsuleCapsule(wa, wb, contact);
                }

                if (hit) {
                    contact.point_a = wa.center + contact.normal * wa.radius; // Approximate
                    contact.point_b = wb.center - contact.normal * wb.radius;
                    result.contacts.push_back(contact);
                }
            }
        }

        if (!result.contacts.empty()) {
            result.is_trigger = false; // Would check shape flags
            results.push_back(result);
        }
    }

    return results;
}

// =============================================================================
// Full Step
// =============================================================================

void CollisionSystem::Step(fern::Scene& scene, f32 dt) {
    // Update world shapes for all colliders
    scene.ForEach<TransformComponent, ColliderComponent>([&](TransformComponent& transform, ColliderComponent& collider) {
        collider.world_shapes.resize(collider.shapes.size());
        for (size_t i = 0; i < collider.shapes.size(); ++i) {
            collider.world_shapes[i] = GetWorldShape(collider.shapes[i], transform);
        }
    });

    // Broad phase
    auto pairs = BroadPhase(scene);

    // Narrow phase
    auto collisions = NarrowPhase(scene, pairs);

    // Resolve collisions (simplified)
    for (const auto& col : collisions) {
        auto* body_a = scene.GetComponent<RigidBodyComponent>(col.entity_a);
        auto* body_b = scene.GetComponent<RigidBodyComponent>(col.entity_b);
        auto* transform_a = scene.GetComponent<TransformComponent>(col.entity_a);
        auto* transform_b = scene.GetComponent<TransformComponent>(col.entity_b);

        if (!transform_a || !transform_b) continue;

        // Simple position-based resolution
        for (const auto& contact : col.contacts) {
            glm::vec3 normal = contact.normal;
            f32 penetration = contact.penetration;

            if (penetration <= 0) continue;

            // Static vs dynamic resolution
            if (body_a && body_a->type == RigidBodyComponent::Type::Static &&
                body_b && body_b->type == RigidBodyComponent::Type::Static) {
                continue; // Both static, can't resolve
            }

            if (body_a && body_a->type != RigidBodyComponent::Type::Static &&
                body_b && body_b->type != RigidBodyComponent::Type::Static) {
                // Both dynamic - split
                transform_a->position -= normal * penetration * 0.5f;
                transform_b->position += normal * penetration * 0.5f;
            } else if (body_a && body_a->type != RigidBodyComponent::Type::Static) {
                // A is movable
                transform_a->position -= normal * penetration;
            } else if (body_b && body_b->type != RigidBodyComponent::Type::Static) {
                // B is movable
                transform_b->position += normal * penetration;
            }
        }
    }

    // Integrate physics for dynamic bodies
    scene.ForEach<TransformComponent, RigidBodyComponent>([&](TransformComponent& transform, RigidBodyComponent& body) {
        if (body.type == RigidBodyComponent::Type::Dynamic) {
            // Apply gravity
            if (body.gravity_enabled) {
                body.accumulated_force += glm::vec3(0, -9.81f, 0) * body.mass;
            }

            // Integrate
            glm::vec3 acceleration = body.accumulated_force / body.mass;
            body.velocity += acceleration * dt;
            body.velocity *= (1.0f - body.linear_damping * dt);

            transform.position += body.velocity * dt;

            // Angular
            // ... simplified

            body.ClearForces();
        }
    });
}

// =============================================================================
// Raycast
// =============================================================================

RaycastHit CollisionSystem::Raycast(fern::Scene& scene, const RaycastQuery& query) {
    RaycastHit best_hit;
    best_hit.distance = query.max_distance;

    scene.ForEach<TransformComponent, ColliderComponent>([&](TransformComponent& transform, ColliderComponent& collider) {
        if (query.filter && !query.filter(transform.entity)) return;
        if (!query.hit_triggers) {
            // Skip trigger shapes
        }

        for (u32 i = 0; i < collider.shapes.size(); ++i) {
            const auto& shape = collider.shapes[i];
            CollisionShape ws = GetWorldShape(shape, transform);

            f32 t = FLT_MAX;
            bool hit = false;
            glm::vec3 normal{0, 0, 0};

            // Ray-sphere
            if (ws.type == CollisionShapeType::Sphere) {
                glm::vec3 oc = query.origin - ws.center;
                f32 a = glm::dot(query.direction, query.direction);
                f32 b = 2.0f * glm::dot(oc, query.direction);
                f32 c = glm::dot(oc, oc) - ws.radius * ws.radius;
                f32 disc = b * b - 4 * a * c;

                if (disc >= 0) {
                    f32 sqrt_disc = std::sqrt(disc);
                    f32 t1 = (-b - sqrt_disc) / (2 * a);
                    f32 t2 = (-b + sqrt_disc) / (2 * a);

                    if (t1 > 0 && t1 < t) t = t1;
                    if (t2 > 0 && t2 < t) t = t2;

                    if (t < query.max_distance) {
                        hit = true;
                        normal = (query.origin + query.direction * t - ws.center) / ws.radius;
                    }
                }
            }
            // Ray-box (simplified)
            else if (ws.type == CollisionShapeType::Box) {
                // Slab method
                f32 tmin = -FLT_MAX, tmax = FLT_MAX;
                for (int d = 0; d < 3; ++d) {
                    if (std::abs(query.direction[d]) < 0.0001f) {
                        if (query.origin[d] < ws.center[d] - ws.half_extents[d] ||
                            query.origin[d] > ws.center[d] + ws.half_extents[d]) {
                            tmin = FLT_MAX; break;
                        }
                    } else {
                        f32 inv_d = 1.0f / query.direction[d];
                        f32 t1 = (ws.center[d] - ws.half_extents[d] - query.origin[d]) * inv_d;
                        f32 t2 = (ws.center[d] + ws.half_extents[d] - query.origin[d]) * inv_d;
                        if (t1 > t2) std::swap(t1, t2);
                        tmin = std::max(tmin, t1);
                        tmax = std::min(tmax, t2);
                        if (tmin > tmax) { tmin = FLT_MAX; break; }
                    }
                }
                if (tmin >= 0 && tmin < t && tmin < query.max_distance) {
                    t = tmin;
                    hit = true;
                    // Determine normal from hit face
                    normal = {0, 0, 0};
                    for (int d = 0; d < 3; ++d) {
                        f32 hit_coord = query.origin[d] + query.direction[d] * t;
                        if (std::abs(hit_coord - (ws.center[d] - ws.half_extents[d])) < 0.01f) normal[d] = -1;
                        else if (std::abs(hit_coord - (ws.center[d] + ws.half_extents[d])) < 0.01f) normal[d] = 1;
                    }
                    if (normal == glm::vec3(0)) normal = {0, 1, 0};
                }
            }

            if (hit && t < best_hit.distance) {
                best_hit.hit = true;
                best_hit.entity = transform.entity;
                best_hit.distance = t;
                best_hit.point = query.origin + query.direction * t;
                best_hit.normal = normal;
                best_hit.shape_index = i;
            }
        }
    });

    return best_hit;
}

std::vector<EntityID> CollisionSystem::QuerySphere(fern::Scene& scene, const glm::vec3& center, f32 radius, u32 layer_mask) {
    std::vector<EntityID> results;

    scene.ForEach<TransformComponent, ColliderComponent>([&](TransformComponent& transform, ColliderComponent& collider) {
        for (const auto& shape : collider.shapes) {
            if ((shape.collision_layer & layer_mask) == 0) continue;

            CollisionShape ws = GetWorldShape(shape, transform);
            f32 dist_sq = 0.0f;

            if (ws.type == CollisionShapeType::Sphere) {
                dist_sq = glm::length2(ws.center - center);
                if (dist_sq <= (ws.radius + radius) * (ws.radius + radius)) {
                    results.push_back(transform.entity);
                    break;
                }
            } else if (ws.type == CollisionShapeType::Box) {
                // Box-sphere test
                glm::vec3 closest = glm::clamp(center, ws.center - ws.half_extents, ws.center + ws.half_extents);
                dist_sq = glm::length2(closest - center);
                if (dist_sq <= radius * radius) {
                    results.push_back(transform.entity);
                    break;
                }
            }
        }
    });

    return results;
}

// =============================================================================
// Sweep Tests
// =============================================================================

CollisionSystem::SweepResult CollisionSystem::SweepSphere(fern::Scene& scene, const glm::vec3& start, const glm::vec3& end, f32 /*radius*/, u32 layer_mask) {
    (void)layer_mask; // suppress unused parameter warning
    SweepResult result;
    glm::vec3 dir = end - start;
    f32 dist = glm::length(dir);
    if (dist < 0.0001f) return result;

    dir /= dist;
    RaycastQuery query;
    query.origin = start;
    query.direction = dir;
    query.max_distance = dist;

    auto hit = Raycast(scene, query);
    if (hit.hit) {
        result.hit = true;
        result.distance = hit.distance;
        result.normal = hit.normal;
        result.entity = hit.entity;
    }
    return result;
}

CollisionSystem::SweepResult CollisionSystem::SweepBox(fern::Scene& scene, const glm::vec3& start, const glm::vec3& end, const glm::vec3& /*half_extents*/, const glm::quat& /*rotation*/, u32 layer_mask) {
    (void)layer_mask; // suppress unused parameter warning
    // Simplified - just sweep the center as sphere
    return SweepSphere(scene, start, end, 0.0f);
}

// =============================================================================
// Debug Drawing
// =============================================================================

void CollisionSystem::DrawDebug(Renderer& renderer, fern::Scene& scene) {
    scene.ForEach<TransformComponent, ColliderComponent>([&](TransformComponent& transform, ColliderComponent& collider) {
        for (const auto& shape : collider.shapes) {
            CollisionShape ws = GetWorldShape(shape, transform);
            glm::vec4 color = shape.trigger ? glm::vec4(0, 1, 1, 0.5f) : glm::vec4(1, 0, 0, 0.5f);

            switch (ws.type) {
                case CollisionShapeType::Sphere:
                    renderer.DrawDebugSphere(ws.center, ws.radius, color);
                    break;
                case CollisionShapeType::Box:
                    renderer.DrawDebugBox(ws.center, ws.half_extents, color);
                    break;
                case CollisionShapeType::Capsule:
                    // Draw as two spheres + cylinder (simplified)
                    renderer.DrawDebugSphere(ws.center + glm::vec3(0, ws.capsule_height * 0.5f, 0), ws.capsule_radius, color);
                    renderer.DrawDebugSphere(ws.center - glm::vec3(0, ws.capsule_height * 0.5f, 0), ws.capsule_radius, color);
                    break;
                default:
                    break;
            }
        }
    });
}

} // namespace fern