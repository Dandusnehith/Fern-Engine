#include "fern/render/renderer.hpp"
#include "fern/core/core.hpp"
#include <glad/glad.h>
#include <algorithm>

namespace fern {

SpriteBatch::~SpriteBatch() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (shader_) glDeleteProgram(shader_);
}

Result<void> SpriteBatch::Initialize(u32 max_sprites) {
    max_sprites_ = max_sprites;
    vertices_.reserve(max_sprites * 4);
    indices_.reserve(max_sprites * 6);

    // Generate indices for quads
    for (u32 i = 0; i < max_sprites; ++i) {
        u32 base = i * 4;
        indices_.push_back(base + 0);
        indices_.push_back(base + 1);
        indices_.push_back(base + 2);
        indices_.push_back(base + 2);
        indices_.push_back(base + 3);
        indices_.push_back(base + 0);
    }

    // Create shader
    const char* vert_src = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in vec4 aColor;
layout(location = 3) in float aTexId;

uniform mat4 uViewProjection;

out vec2 vTexCoord;
out vec4 vColor;
flat out float vTexId;

void main() {
    vTexCoord = aTexCoord;
    vColor = aColor;
    vTexId = aTexId;
    gl_Position = uViewProjection * vec4(aPos, 1.0);
}
)";

    const char* frag_src = R"(
#version 330 core
in vec2 vTexCoord;
in vec4 vColor;
flat in float vTexId;

uniform sampler2D uTextures[32];

out vec4 FragColor;

void main() {
    int texIndex = int(vTexId + 0.5);
    vec4 texColor = texture(uTextures[texIndex], vTexCoord);
    FragColor = vColor * texColor;
}
)";

    u32 vert = glCreateShader(GL_VERTEX_SHADER);
    const char* vs = vert_src;
    glShaderSource(vert, 1, &vs, nullptr);
    glCompileShader(vert);

    u32 frag = glCreateShader(GL_FRAGMENT_SHADER);
    const char* fs = frag_src;
    glShaderSource(frag, 1, &fs, nullptr);
    glCompileShader(frag);

    shader_ = glCreateProgram();
    glAttachShader(shader_, vert);
    glAttachShader(shader_, frag);
    glLinkProgram(shader_);

    GLint success;
    glGetProgramiv(shader_, GL_LINK_STATUS, &success);
    if (!success) {
        GLint log_len;
        glGetProgramiv(shader_, GL_INFO_LOG_LENGTH, &log_len);
        std::string log(log_len, '\0');
        glGetProgramInfoLog(shader_, log_len, nullptr, log.data());
        FERN_LOG_ERROR("SpriteBatch", "Shader link failed: {}", log.c_str());
        return fern::ErrorResult<void>(fern::ErrorCode::ShaderLinkFailed, log);
    }

    glDeleteShader(vert);
    glDeleteShader(frag);

    // Create VAO/VBO
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, max_sprites * 4 * sizeof(SpriteVertex), nullptr, GL_DYNAMIC_DRAW);

    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, position));
    // TexCoord
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, texcoord));
    // Color
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, color));
    // Texture ID
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), (void*)offsetof(SpriteVertex, texture_id));

    glBindVertexArray(0);

    FERN_LOG_DEBUG("SpriteBatch", "Initialized with max {} sprites", max_sprites);
    return {};
}

void SpriteBatch::Begin() {
    vertices_.clear();
    texture_count_ = 0;
    std::fill(std::begin(texture_slots_), std::end(texture_slots_), 0);
}

void SpriteBatch::End() {
    // Nothing needed here, Flush does the work
}

u32 SpriteBatch::GetTextureSlot(Texture* texture) {
    u32 id = texture->GetID();
    for (u32 i = 0; i < texture_count_; ++i) {
        if (texture_slots_[i] == id) return i;
    }
    if (texture_count_ < 32) {
        texture_slots_[texture_count_] = id;
        return texture_count_++;
    }
    // Texture array full - use slot 0 as fallback
    return 0;
}

void SpriteBatch::Draw(const Sprite& sprite, const glm::mat4& transform) {
    if (!sprite.texture || !sprite.texture->IsValid()) return;

    u32 tex_slot = GetTextureSlot(sprite.texture);

    // Calculate quad corners in local space
    glm::vec2 half_size = sprite.size * 0.5f;
    glm::vec2 pivot_offset = sprite.size * sprite.pivot;

    // Local corners (before transform)
    glm::vec3 corners[4] = {
        {-pivot_offset.x, 0, -pivot_offset.y},                          // Bottom-left
        {half_size.x - pivot_offset.x, 0, -pivot_offset.y},             // Bottom-right
        {half_size.x - pivot_offset.x, 0, half_size.y - pivot_offset.y}, // Top-right
        {-pivot_offset.x, 0, half_size.y - pivot_offset.y}              // Top-left
    };

    // UV coordinates
    glm::vec2 uvs[4] = {
        {sprite.uv_min.x, sprite.uv_max.y},
        {sprite.uv_max.x, sprite.uv_max.y},
        {sprite.uv_max.x, sprite.uv_min.y},
        {sprite.uv_min.x, sprite.uv_min.y}
    };

    // Apply transform to each corner
    for (int i = 0; i < 4; ++i) {
        SpriteVertex v;
        v.position = glm::vec3(transform * glm::vec4(corners[i], 1.0f));
        v.texcoord = uvs[i];
        v.color = sprite.color;
        v.texture_id = static_cast<f32>(tex_slot);
        vertices_.push_back(v);
    }
}

void SpriteBatch::Flush(const Camera& camera) {
    if (vertices_.empty()) return;

    glUseProgram(shader_);

    // Bind textures
    for (u32 i = 0; i < texture_count_; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, texture_slots_[i]);
    }

    // Set view-projection
    auto vp = camera.GetViewProjectionMatrix();
    i32 vp_loc = glGetUniformLocation(shader_, "uViewProjection");
    if (vp_loc >= 0) {
        glUniformMatrix4fv(vp_loc, 1, GL_FALSE, &vp[0][0]);
    }

    // Update vertex buffer
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, vertices_.size() * sizeof(SpriteVertex), vertices_.data());

    // Draw
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE); // Don't write depth for transparent sprites

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices_.size()));

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);

    glBindVertexArray(0);
}

} // namespace fern