#include "fern/render/camera.hpp"
#include "fern/core/core.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

namespace fern {

Camera::Camera(const CameraSettings& settings) : settings_(settings) {
    UpdateMatrices();
}

void Camera::UpdateMatrices() const {
    // View matrix
    glm::vec3 forward = GetForward();
    glm::vec3 up = GetUp();
    view_matrix_ = glm::lookAt(position_, position_ + forward, up);

    // Projection matrix
    if (settings_.projection == CameraProjection::Orthographic) {
        f32 half_height = settings_.ortho_size * 0.5f;
        f32 half_width = half_height * settings_.aspect_ratio;
        proj_matrix_ = glm::ortho(-half_width, half_width, -half_height, half_height,
                                  settings_.ortho_near, settings_.ortho_far);
    } else {
        proj_matrix_ = glm::perspective(glm::radians(settings_.fov),
                                        settings_.aspect_ratio,
                                        settings_.persp_near, settings_.persp_far);
    }

    view_proj_matrix_ = proj_matrix_ * view_matrix_;
    matrices_dirty_ = false;
}

glm::mat4 Camera::GetProjectionMatrix() const {
    if (matrices_dirty_) UpdateMatrices();
    return proj_matrix_;
}

glm::mat4 Camera::GetViewMatrix() const {
    if (matrices_dirty_) UpdateMatrices();
    return view_matrix_;
}

glm::mat4 Camera::GetViewProjectionMatrix() const {
    if (matrices_dirty_) UpdateMatrices();
    return view_proj_matrix_;
}

fern::FrustumPlanes Camera::GetFrustumPlanes() const {
    auto vp = GetViewProjectionMatrix();
    fern::FrustumPlanes result;
    auto& planes = result.planes;

    // Left
    planes[0].normal = glm::vec3(vp[0][3] + vp[0][0], vp[1][3] + vp[1][0], vp[2][3] + vp[2][0]);
    planes[0].distance = vp[3][3] + vp[3][0];
    // Right
    planes[1].normal = glm::vec3(vp[0][3] - vp[0][0], vp[1][3] - vp[1][0], vp[2][3] - vp[2][0]);
    planes[1].distance = vp[3][3] - vp[3][0];
    // Bottom
    planes[2].normal = glm::vec3(vp[0][3] + vp[0][1], vp[1][3] + vp[1][1], vp[2][3] + vp[2][1]);
    planes[2].distance = vp[3][3] + vp[3][1];
    // Top
    planes[3].normal = glm::vec3(vp[0][3] - vp[0][1], vp[1][3] - vp[1][1], vp[2][3] - vp[2][1]);
    planes[3].distance = vp[3][3] - vp[3][1];
    // Near
    planes[4].normal = glm::vec3(vp[0][3] + vp[0][2], vp[1][3] + vp[1][2], vp[2][3] + vp[2][2]);
    planes[4].distance = vp[3][3] + vp[3][2];
    // Far
    planes[5].normal = glm::vec3(vp[0][3] - vp[0][2], vp[1][3] - vp[1][2], vp[2][3] - vp[2][2]);
    planes[5].distance = vp[3][3] - vp[3][2];

    // Normalize
    for (auto& p : planes) {
        f32 len = glm::length(p.normal);
        p.normal /= len;
        p.distance /= len;
    }

    return result;
}

bool Camera::IsSphereVisible(const glm::vec3& center, f32 radius) const {
    auto frustum = GetFrustumPlanes();
    for (const auto& p : frustum.planes) {
        if (glm::dot(p.normal, center) + p.distance < -radius) {
            return false;
        }
    }
    return true;
}

bool Camera::IsBoxVisible(const glm::vec3& min, const glm::vec3& max) const {
    auto frustum = GetFrustumPlanes();
    for (const auto& p : frustum.planes) {
        // Find the positive vertex (furthest in direction of normal)
        glm::vec3 p_vertex = min;
        if (p.normal.x >= 0) p_vertex.x = max.x;
        if (p.normal.y >= 0) p_vertex.y = max.y;
        if (p.normal.z >= 0) p_vertex.z = max.z;

        if (glm::dot(p.normal, p_vertex) + p.distance < 0) {
            return false;
        }
    }
    return true;
}

glm::vec2 Camera::WorldToScreen(const glm::vec3& world, i32 viewport_w, i32 viewport_h) const {
    auto clip = GetViewProjectionMatrix() * glm::vec4(world, 1.0f);
    if (clip.w == 0.0f) return {-1, -1};

    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    return {
        (ndc.x + 1.0f) * 0.5f * viewport_w,
        (1.0f - ndc.y) * 0.5f * viewport_h
    };
}

glm::vec3 Camera::ScreenToWorld(const glm::vec2& screen, f32 world_z, i32 viewport_w, i32 viewport_h) const {
    f32 ndc_x = (screen.x / viewport_w) * 2.0f - 1.0f;
    f32 ndc_y = 1.0f - (screen.y / viewport_h) * 2.0f;

    glm::mat4 inv_vp = glm::inverse(GetViewProjectionMatrix());
    glm::vec4 near_clip = inv_vp * glm::vec4(ndc_x, ndc_y, -1.0f, 1.0f);
    glm::vec4 far_clip = inv_vp * glm::vec4(ndc_x, ndc_y, 1.0f, 1.0f);

    near_clip /= near_clip.w;
    far_clip /= far_clip.w;

    // Interpolate to find world_z
    f32 t = (world_z - near_clip.z) / (far_clip.z - near_clip.z);
    t = Clamp(t, 0.0f, 1.0f);

    return glm::mix(glm::vec3(near_clip), glm::vec3(far_clip), t);
}

glm::vec3 Camera::ScreenToWorldRay(const glm::vec2& screen, i32 viewport_w, i32 viewport_h) const {
    f32 ndc_x = (screen.x / viewport_w) * 2.0f - 1.0f;
    f32 ndc_y = 1.0f - (screen.y / viewport_h) * 2.0f;

    glm::mat4 inv_vp = glm::inverse(GetViewProjectionMatrix());
    glm::vec4 near_clip = inv_vp * glm::vec4(ndc_x, ndc_y, -1.0f, 1.0f);
    glm::vec4 far_clip = inv_vp * glm::vec4(ndc_x, ndc_y, 1.0f, 1.0f);

    near_clip /= near_clip.w;
    far_clip /= far_clip.w;

    return glm::normalize(glm::vec3(far_clip) - glm::vec3(near_clip));
}

// =============================================================================
// CameraController
// =============================================================================

CameraController::CameraController(Camera& camera, const CameraControllerConfig& config)
    : camera_(&camera), config_(config) {
    // Set initial rotation for 3/4 view
    camera_->SetEulerAngles(-35.0f, 45.0f, 0.0f);
}

void CameraController::Update(f32 dt, const glm::vec3& target_position) {
    target_position_ = target_position;

    // Calculate desired position
    f32 ortho_size = Lerp(config_.min_ortho_size, config_.max_ortho_size, zoom_level_);
    camera_->SetOrthoSize(ortho_size);

    glm::vec3 desired_pos = target_position_ + config_.offset;

    // Apply bounds
    if (has_bounds_) {
        desired_pos.x = Clamp(desired_pos.x, bounds_min_.x, bounds_max_.x);
        desired_pos.y = Clamp(desired_pos.y, bounds_min_.y, bounds_max_.y);
        desired_pos.z = Clamp(desired_pos.z, bounds_min_.z, bounds_max_.z);
    }

    // Smooth follow
    if (config_.smooth_follow) {
        f32 t = 1.0f - std::exp(-config_.follow_speed * dt);
        camera_->SetPosition(glm::mix(camera_->GetPosition(), desired_pos, t));
    } else {
        camera_->SetPosition(desired_pos);
    }

    // Screen shake
    if (shake_timer_ > 0.0f) {
        shake_timer_ -= dt;
        f32 intensity = shake_intensity_ * (shake_timer_ / 0.5f); // Fade out
        glm::vec3 shake_offset = {
            (static_cast<f32>(rand()) / RAND_MAX - 0.5f) * 2.0f * intensity,
            (static_cast<f32>(rand()) / RAND_MAX - 0.5f) * 2.0f * intensity,
            0.0f
        };
        camera_->Translate(shake_offset);
    }
}

} // namespace fern