#include "fern/render/renderer.hpp"
#include "fern/core/core.hpp"
#include <fstream>
#include <glad/glad.h>

namespace fern {

Shader::~Shader() {
    if (id_) {
        glDeleteProgram(id_);
        id_ = 0;
    }
}

Shader::Shader(Shader&& other) noexcept : id_(other.id_), uniform_cache_(std::move(other.uniform_cache_)) {
    other.id_ = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (id_) glDeleteProgram(id_);
        id_ = other.id_;
        uniform_cache_ = std::move(other.uniform_cache_);
        other.id_ = 0;
    }
    return *this;
}

Result<void> Shader::LoadFromFile(std::string_view vert_path, std::string_view frag_path) {
    // Read vertex shader
    std::ifstream vert_file(vert_path.data());
    if (!vert_file.is_open()) {
        return fern::VoidErrorResult(fern::ErrorCode::FileNotFound, std::format("Vertex shader not found: {}", vert_path));
    }
    std::string vert_src((std::istreambuf_iterator<char>(vert_file)), std::istreambuf_iterator<char>());

    // Read fragment shader
    std::ifstream frag_file(frag_path.data());
    if (!frag_file.is_open()) {
        return fern::VoidErrorResult(fern::ErrorCode::FileNotFound, std::format("Fragment shader not found: {}", frag_path));
    }
    std::string frag_src((std::istreambuf_iterator<char>(frag_file)), std::istreambuf_iterator<char>());

    return LoadFromSource(vert_src, frag_src);
}

Result<void> Shader::LoadFromSource(std::string_view vert_src, std::string_view frag_src) {
    if (id_) {
        glDeleteProgram(id_);
        id_ = 0;
    }
    uniform_cache_.clear();

    // Create a temporary renderer to use its static shader compilation methods
    // We'll use the static methods from Renderer class
    auto vert = Renderer::CompileShader(GL_VERTEX_SHADER, vert_src);
    if (!vert) return vert;

    auto frag = Renderer::CompileShader(GL_FRAGMENT_SHADER, frag_src);
    if (!frag) return frag;

    auto program = Renderer::LinkProgram(vert.value(), frag.value());

    glDeleteShader(vert.value());
    glDeleteShader(frag.value());

    if (!program) return program;

    id_ = program.value();
    FERN_LOG_DEBUG("Shader", "Loaded shader program {}", id_);
    return {};
}

i32 Shader::GetUniformLocation(std::string_view name) const {
    auto it = uniform_cache_.find(std::string(name));
    if (it != uniform_cache_.end()) return it->second;

    i32 loc = glGetUniformLocation(id_, name.data());
    uniform_cache_[std::string(name)] = loc;
    return loc;
}

void Shader::SetInt(std::string_view name, i32 value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniform1i(loc, value);
}

void Shader::SetFloat(std::string_view name, f32 value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniform1f(loc, value);
}

void Shader::SetVec2(std::string_view name, const glm::vec2& value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniform2fv(loc, 1, &value[0]);
}

void Shader::SetVec3(std::string_view name, const glm::vec3& value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniform3fv(loc, 1, &value[0]);
}

void Shader::SetVec4(std::string_view name, const glm::vec4& value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniform4fv(loc, 1, &value[0]);
}

void Shader::SetMat3(std::string_view name, const glm::mat3& value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniformMatrix3fv(loc, 1, GL_FALSE, &value[0][0]);
}

void Shader::SetMat4(std::string_view name, const glm::mat4& value) const {
    i32 loc = GetUniformLocation(name);
    if (loc >= 0) glUniformMatrix4fv(loc, 1, GL_FALSE, &value[0][0]);
}

} // namespace fern