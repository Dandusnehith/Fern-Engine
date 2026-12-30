#include "fern/render/renderer.hpp"
#include "fern/core/core.hpp"
#include <glad/glad.h>

namespace fern {

Mesh::~Mesh() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
}

Mesh::Mesh(Mesh&& other) noexcept
    : vao_(other.vao_), vbo_(other.vbo_), ebo_(other.ebo_),
      index_count_(other.index_count_), vertex_count_(other.vertex_count_) {
    other.vao_ = 0;
    other.vbo_ = 0;
    other.ebo_ = 0;
    other.index_count_ = 0;
    other.vertex_count_ = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        if (vao_) glDeleteVertexArrays(1, &vao_);
        if (vbo_) glDeleteBuffers(1, &vbo_);
        if (ebo_) glDeleteBuffers(1, &ebo_);
        vao_ = other.vao_;
        vbo_ = other.vbo_;
        ebo_ = other.ebo_;
        index_count_ = other.index_count_;
        vertex_count_ = other.vertex_count_;
        other.vao_ = 0;
        other.vbo_ = 0;
        other.ebo_ = 0;
        other.index_count_ = 0;
        other.vertex_count_ = 0;
    }
    return *this;
}

Result<void> Mesh::CreateFromData(const MeshData& data) {
    if (vao_) {
        glDeleteVertexArrays(1, &vao_);
        glDeleteBuffers(1, &vbo_);
        if (ebo_) glDeleteBuffers(1, &ebo_);
    }

    vertex_count_ = static_cast<u32>(data.vertices.size());
    index_count_ = static_cast<u32>(data.indices.size());

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, data.vertices.size() * sizeof(Vertex), data.vertices.data(), GL_STATIC_DRAW);

    if (!data.indices.empty()) {
        glGenBuffers(1, &ebo_);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, data.indices.size() * sizeof(u32), data.indices.data(), GL_STATIC_DRAW);
    }

    // Position (location 0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // Normal (location 1)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // Texcoord (location 2)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texcoord));

    // Color (location 3)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (ebo_) glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    FERN_LOG_DEBUG("Mesh", "Created mesh: {} vertices, {} indices", vertex_count_, index_count_);
    return {};
}

void Mesh::CreateQuad(f32 width, f32 height, const glm::vec2& uv_min, const glm::vec2& uv_max) {
    f32 hw = width * 0.5f;
    f32 hh = height * 0.5f;

    MeshData data;
    data.vertices = {
        // Position            Normal        Texcoord          Color
        {{-hw, 0, -hh}, {0, 1, 0}, {uv_min.x, uv_max.y}, {1, 1, 1, 1}}, // Bottom-left
        {{ hw, 0, -hh}, {0, 1, 0}, {uv_max.x, uv_max.y}, {1, 1, 1, 1}}, // Bottom-right
        {{ hw, 0,  hh}, {0, 1, 0}, {uv_max.x, uv_min.y}, {1, 1, 1, 1}}, // Top-right
        {{-hw, 0,  hh}, {0, 1, 0}, {uv_min.x, uv_min.y}, {1, 1, 1, 1}}, // Top-left
    };
    data.indices = {0, 1, 2, 2, 3, 0};

    CreateFromData(data);
}

void Mesh::CreateCube(f32 size) {
    f32 hs = size * 0.5f;

    MeshData data;
    // 8 vertices for a cube
    data.vertices = {
        // Front face
        {{-hs, -hs,  hs}, { 0,  0,  1}, {0, 0}, {1,1,1,1}},
        {{ hs, -hs,  hs}, { 0,  0,  1}, {1, 0}, {1,1,1,1}},
        {{ hs,  hs,  hs}, { 0,  0,  1}, {1, 1}, {1,1,1,1}},
        {{-hs,  hs,  hs}, { 0,  0,  1}, {0, 1}, {1,1,1,1}},
        // Back face
        {{-hs, -hs, -hs}, { 0,  0, -1}, {1, 0}, {1,1,1,1}},
        {{ hs, -hs, -hs}, { 0,  0, -1}, {0, 0}, {1,1,1,1}},
        {{ hs,  hs, -hs}, { 0,  0, -1}, {0, 1}, {1,1,1,1}},
        {{-hs,  hs, -hs}, { 0,  0, -1}, {1, 1}, {1,1,1,1}},
        // Left face
        {{-hs, -hs, -hs}, {-1,  0,  0}, {0, 0}, {1,1,1,1}},
        {{-hs, -hs,  hs}, {-1,  0,  0}, {1, 0}, {1,1,1,1}},
        {{-hs,  hs,  hs}, {-1,  0,  0}, {1, 1}, {1,1,1,1}},
        {{-hs,  hs, -hs}, {-1,  0,  0}, {0, 1}, {1,1,1,1}},
        // Right face
        {{ hs, -hs,  hs}, { 1,  0,  0}, {0, 0}, {1,1,1,1}},
        {{ hs, -hs, -hs}, { 1,  0,  0}, {1, 0}, {1,1,1,1}},
        {{ hs,  hs, -hs}, { 1,  0,  0}, {1, 1}, {1,1,1,1}},
        {{ hs,  hs,  hs}, { 1,  0,  0}, {0, 1}, {1,1,1,1}},
        // Top face
        {{-hs,  hs,  hs}, { 0,  1,  0}, {0, 1}, {1,1,1,1}},
        {{ hs,  hs,  hs}, { 0,  1,  0}, {1, 1}, {1,1,1,1}},
        {{ hs,  hs, -hs}, { 0,  1,  0}, {1, 0}, {1,1,1,1}},
        {{-hs,  hs, -hs}, { 0,  1,  0}, {0, 0}, {1,1,1,1}},
        // Bottom face
        {{-hs, -hs, -hs}, { 0, -1,  0}, {0, 0}, {1,1,1,1}},
        {{ hs, -hs, -hs}, { 0, -1,  0}, {1, 0}, {1,1,1,1}},
        {{ hs, -hs,  hs}, { 0, -1,  0}, {1, 1}, {1,1,1,1}},
        {{-hs, -hs,  hs}, { 0, -1,  0}, {0, 1}, {1,1,1,1}},
    };

    data.indices = {
        0, 1, 2, 2, 3, 0,       // Front
        4, 5, 6, 6, 7, 4,       // Back
        8, 9, 10, 10, 11, 8,    // Left
        12, 13, 14, 14, 15, 12, // Right
        16, 17, 18, 18, 19, 16, // Top
        20, 21, 22, 22, 23, 20  // Bottom
    };

    CreateFromData(data);
}

} // namespace fern