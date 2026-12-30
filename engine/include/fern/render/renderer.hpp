#pragma once

// Fern Engine - Renderer (OpenGL 3.3 Core)

#include "fern/core/core.hpp"
#include "fern/render/camera.hpp"
#include <glad/glad.h>
#include <vector>
#include <string>
#include <functional>

namespace fern {

// =============================================================================
// Render Types
// =============================================================================

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texcoord;
    glm::vec4 color = {1, 1, 1, 1};
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<u32> indices;
};

enum class PrimitiveType : u8 {
    Triangles = 0,
    Lines,
    Points
};

enum class RenderLayer : u16 {
    Background = 0,
    Terrain = 100,
    Objects = 200,
    Characters = 300,
    Particles = 400,
    UI_Background = 1000,
    UI = 1100,
    UI_Overlay = 1200,
    Debug = 10000
};

struct DrawCall {
    u32 vao = 0;
    u32 index_count = 0;
    u32 vertex_count = 0;
    PrimitiveType primitive = PrimitiveType::Triangles;
    u32 shader_id = 0;
    u32 texture_id = 0;
    glm::mat4 model = glm::mat4(1.0f);
    RenderLayer layer = RenderLayer::Objects;
    bool depth_test = true;
    bool depth_write = true;
    bool blend = false;
    bool cull_face = true;
};

struct DebugDrawCmd {
    enum class Type : u8 { Line, Box, Sphere, Circle, Cross } type;
    glm::vec3 start;
    glm::vec3 end;
    glm::vec4 color;
    f32 thickness = 1.0f;
    f32 radius = 0.0f;
    glm::mat4 transform = glm::mat4(1.0f);
};

// =============================================================================
// Renderer
// =============================================================================

class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    // Initialize with window size
    Result<void> Initialize(i32 width, i32 height);

    // Shutdown
    void Shutdown();

    // Frame control
    void BeginFrame(const Camera& camera);
    void EndFrame();

    // Viewport
    void SetViewport(i32 x, i32 y, i32 width, i32 height);
    void SetClearColor(const glm::vec4& color) { clear_color_ = color; }

    // Draw mesh (immediate mode for now)
    void DrawMesh(u32 vao, u32 index_count, u32 shader_id, const glm::mat4& model,
                  RenderLayer layer = RenderLayer::Objects, u32 texture_id = 0,
                  bool depth_test = true, bool blend = false);

    // Submit draw call for sorted rendering
    void SubmitDrawCall(const DrawCall& call);

    // Debug drawing
    void DrawDebugLine(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color, f32 thickness = 1.0f);
    void DrawDebugBox(const glm::vec3& center, const glm::vec3& half_extents, const glm::vec4& color, f32 thickness = 1.0f);
    void DrawDebugSphere(const glm::vec3& center, f32 radius, const glm::vec4& color, f32 thickness = 1.0f);
    void DrawDebugCross(const glm::vec3& center, f32 size, const glm::vec4& color, f32 thickness = 1.0f);

    // Stats
    struct Stats {
        u32 draw_calls = 0;
        u32 triangles = 0;
        u32 vertices = 0;
        u32 texture_binds = 0;
        u32 shader_binds = 0;
    };
    const Stats& GetStats() const { return stats_; }
    void ResetStats() { stats_ = {}; }

    // Blend modes
    void SetBlendMode(bool enabled, GLenum src = GL_SRC_ALPHA, GLenum dst = GL_ONE_MINUS_SRC_ALPHA);
    void SetDepthTest(bool enabled) { depth_test_enabled_ = enabled; }
    void SetCullFace(bool enabled) { cull_face_enabled_ = enabled; }

public:
    // Shader compilation helper
    static Result<u32> CompileShader(GLenum type, std::string_view source);
    static Result<u32> LinkProgram(u32 vert, u32 frag);

private:
    // Frame rendering
    void FlushDrawCalls();
    void RenderDebugGeometry();

    // OpenGL state
    u32 debug_vao_ = 0;
    u32 debug_vbo_ = 0;
    u32 debug_shader_ = 0;
    std::vector<DebugDrawCmd> debug_commands_;

    std::vector<DrawCall> draw_calls_;
    Stats stats_;

    Camera current_camera_;
    glm::vec4 clear_color_ = {0.2f, 0.3f, 0.3f, 1.0f};

    bool depth_test_enabled_ = true;
    bool cull_face_enabled_ = true;
    bool blend_enabled_ = false;
    GLenum blend_src_ = GL_SRC_ALPHA;
    GLenum blend_dst_ = GL_ONE_MINUS_SRC_ALPHA;

    i32 viewport_x_ = 0;
    i32 viewport_y_ = 0;
    i32 viewport_width_ = 0;
    i32 viewport_height_ = 0;

    Result<u32> CreateDebugShader();
};

// =============================================================================
// Shader
// =============================================================================

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    Result<void> LoadFromFile(std::string_view vert_path, std::string_view frag_path);
    Result<void> LoadFromSource(std::string_view vert_src, std::string_view frag_src);

    void Bind() const { if (id_) glUseProgram(id_); }
    void Unbind() const { glUseProgram(0); }

    u32 GetID() const { return id_; }
    bool IsValid() const { return id_ != 0; }

    // Uniform setters
    void SetInt(std::string_view name, i32 value) const;
    void SetFloat(std::string_view name, f32 value) const;
    void SetVec2(std::string_view name, const glm::vec2& value) const;
    void SetVec3(std::string_view name, const glm::vec3& value) const;
    void SetVec4(std::string_view name, const glm::vec4& value) const;
    void SetMat3(std::string_view name, const glm::mat3& value) const;
    void SetMat4(std::string_view name, const glm::mat4& value) const;

private:
    u32 id_ = 0;
    mutable std::unordered_map<std::string, i32> uniform_cache_;

    i32 GetUniformLocation(std::string_view name) const;
};

// =============================================================================
// Texture
// =============================================================================

class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    Result<void> LoadFromFile(std::string_view path, bool srgb = false);
    Result<void> LoadFromMemory(const u8* data, usize size, i32 width, i32 height, bool srgb = false);
    void CreateEmpty(i32 width, i32 height, GLenum format = GL_RGBA8, GLenum type = GL_UNSIGNED_BYTE);

    void Bind(u32 slot = 0) const {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, id_);
    }
    static void Unbind(u32 slot = 0) {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    u32 GetID() const { return id_; }
    i32 GetWidth() const { return width_; }
    i32 GetHeight() const { return height_; }
    bool IsValid() const { return id_ != 0; }

    void SetFilter(GLenum min_filter, GLenum mag_filter);
    void SetWrap(GLenum wrap_s, GLenum wrap_t);

private:
    u32 id_ = 0;
    i32 width_ = 0;
    i32 height_ = 0;
    GLenum format_ = GL_RGBA8;
};

// =============================================================================
// Mesh
// =============================================================================

class Mesh {
public:
    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    Result<void> CreateFromData(const MeshData& data);
    void CreateQuad(f32 width, f32 height, const glm::vec2& uv_min = {0, 0}, const glm::vec2& uv_max = {1, 1});
    void CreateCube(f32 size);

    void Bind() const {
        glBindVertexArray(vao_);
    }
    static void Unbind() { glBindVertexArray(0); }

    void Draw() const {
        if (index_count_ > 0) {
            glDrawElements(GL_TRIANGLES, index_count_, GL_UNSIGNED_INT, nullptr);
        } else {
            glDrawArrays(GL_TRIANGLES, 0, vertex_count_);
        }
    }

    u32 GetVAO() const { return vao_; }
    u32 GetIndexCount() const { return index_count_; }
    u32 GetVertexCount() const { return vertex_count_; }
    bool IsValid() const { return vao_ != 0; }

private:
    u32 vao_ = 0;
    u32 vbo_ = 0;
    u32 ebo_ = 0;
    u32 index_count_ = 0;
    u32 vertex_count_ = 0;
};

// =============================================================================
// Sprite (2D Billboard)
// =============================================================================

struct Sprite {
    Texture* texture = nullptr;
    glm::vec2 size = {1, 1};
    glm::vec2 pivot = {0.5f, 0.5f}; // Center pivot by default
    glm::vec4 color = {1, 1, 1, 1};
    glm::vec2 uv_min = {0, 0};
    glm::vec2 uv_max = {1, 1};
    bool billboard = true; // Face camera
    RenderLayer layer = RenderLayer::Objects;
};

class SpriteBatch {
public:
    SpriteBatch() = default;
    ~SpriteBatch();

    Result<void> Initialize(u32 max_sprites = 10000);
    void Begin();
    void End();
    void Draw(const Sprite& sprite, const glm::mat4& transform);
    void Flush(const Camera& camera);

private:
    struct SpriteVertex {
        glm::vec3 position;
        glm::vec2 texcoord;
        glm::vec4 color;
        f32 texture_id;
    };

    u32 GetTextureSlot(Texture* texture);

    u32 vao_ = 0;
    u32 vbo_ = 0;
    u32 shader_ = 0;
    std::vector<SpriteVertex> vertices_;
    std::vector<u32> indices_;
    u32 max_sprites_ = 0;
    u32 texture_slots_[32] = {};
    u32 texture_count_ = 0;
};

} // namespace fern