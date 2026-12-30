#pragma once

// Fern Engine - Camera System

#include "fern/core/core.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>

namespace fern {

// =============================================================================
// Camera Types
// =============================================================================

enum class CameraProjection : u8 {
    Perspective = 0,
    Orthographic
};

struct CameraSettings {
    CameraProjection projection = CameraProjection::Orthographic;

    // Orthographic settings
    f32 ortho_size = 10.0f;      // World units visible vertically
    f32 ortho_near = -100.0f;
    f32 ortho_far = 100.0f;

    // Perspective settings
    f32 fov = 60.0f;             // Degrees
    f32 persp_near = 0.1f;
    f32 persp_far = 1000.0f;

    // Common
    f32 aspect_ratio = 16.0f / 9.0f;
};

// Frustum plane for culling
struct FrustumPlane {
    glm::vec3 normal;
    f32 distance;
};

struct FrustumPlanes {
    FrustumPlane planes[6];
};

class Camera {
public:
    Camera() = default;
    explicit Camera(const CameraSettings& settings);

    // Projection matrix
    glm::mat4 GetProjectionMatrix() const;

    // View matrix
    glm::mat4 GetViewMatrix() const;

    // View-projection matrix
    glm::mat4 GetViewProjectionMatrix() const;

    // Position and orientation
    void SetPosition(const glm::vec3& pos) { position_ = pos; }
    const glm::vec3& GetPosition() const { return position_; }

    void SetRotation(const glm::quat& rot) { rotation_ = rot; }
    const glm::quat& GetRotation() const { return rotation_; }

    void SetEulerAngles(f32 pitch, f32 yaw, f32 roll) {
        rotation_ = glm::quat(glm::radians(glm::vec3(pitch, yaw, roll)));
    }

    // Movement
    void Translate(const glm::vec3& offset) { position_ += offset; }
    void MoveForward(f32 distance) { position_ += GetForward() * distance; }
    void MoveRight(f32 distance) { position_ += GetRight() * distance; }
    void MoveUp(f32 distance) { position_ += GetUp() * distance; }

    // Direction vectors
    glm::vec3 GetForward() const { return rotation_ * glm::vec3(0, 0, -1); }
    glm::vec3 GetRight() const { return rotation_ * glm::vec3(1, 0, 0); }
    glm::vec3 GetUp() const { return rotation_ * glm::vec3(0, 1, 0); }

    // Settings
    const CameraSettings& GetSettings() const { return settings_; }
    void SetSettings(const CameraSettings& s) { settings_ = s; }

    void SetAspectRatio(f32 aspect) { settings_.aspect_ratio = aspect; }
    void SetOrthoSize(f32 size) { settings_.ortho_size = size; }

    // Frustum culling
    FrustumPlanes GetFrustumPlanes() const;
    bool IsSphereVisible(const glm::vec3& center, f32 radius) const;
    bool IsBoxVisible(const glm::vec3& min, const glm::vec3& max) const;

    // Screen <-> World conversion
    glm::vec2 WorldToScreen(const glm::vec3& world, i32 viewport_w, i32 viewport_h) const;
    glm::vec3 ScreenToWorld(const glm::vec2& screen, f32 world_z, i32 viewport_w, i32 viewport_h) const;
    glm::vec3 ScreenToWorldRay(const glm::vec2& screen, i32 viewport_w, i32 viewport_h) const;

private:
    CameraSettings settings_;
    glm::vec3 position_ = {0, 0, 0};
    glm::quat rotation_ = {1, 0, 0, 0};

    mutable glm::mat4 view_matrix_;
    mutable glm::mat4 proj_matrix_;
    mutable glm::mat4 view_proj_matrix_;
    mutable bool matrices_dirty_ = true;

    void UpdateMatrices() const;
};

// =============================================================================
// Camera Controller (for player-following camera)
// =============================================================================

struct CameraControllerConfig {
    f32 follow_speed = 8.0f;       // Lerp speed for position
    f32 rotation_speed = 5.0f;     // Lerp speed for rotation
    f32 zoom_speed = 2.0f;         // Zoom speed
    f32 min_ortho_size = 5.0f;
    f32 max_ortho_size = 25.0f;
    f32 min_persp_fov = 30.0f;
    f32 max_persp_fov = 90.0f;
    glm::vec3 offset = {0, 15, 15}; // Default 3/4 view offset
    bool smooth_follow = true;
};

class CameraController {
public:
    CameraController() = default;
    CameraController(Camera& camera, const CameraControllerConfig& config);

    void Update(f32 dt, const glm::vec3& target_position);
    void SetTarget(const glm::vec3& target) { target_position_ = target; }
    void SetOffset(const glm::vec3& offset) { config_.offset = offset; }
    void SetZoom(f32 zoom) { zoom_level_ = Clamp(zoom, 0.0f, 1.0f); }
    void AddZoom(f32 delta) { SetZoom(zoom_level_ + delta); }

    void SetBounds(const glm::vec3& min, const glm::vec3& max) {
        bounds_min_ = min;
        bounds_max_ = max;
        has_bounds_ = true;
    }
    void ClearBounds() { has_bounds_ = false; }

    void Shake(f32 intensity, f32 duration) {
        shake_intensity_ = intensity;
        shake_timer_ = duration;
    }

private:
    Camera* camera_ = nullptr;
    CameraControllerConfig config_;
    glm::vec3 target_position_ = {0, 0, 0};
    f32 zoom_level_ = 0.5f; // 0 = min, 1 = max
    bool has_bounds_ = false;
    glm::vec3 bounds_min_, bounds_max_;

    // Screen shake
    f32 shake_intensity_ = 0.0f;
    f32 shake_timer_ = 0.0f;

    void ApplyBounds();
    void ApplyShake(f32 dt);
};

} // namespace fern