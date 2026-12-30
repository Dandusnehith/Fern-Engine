#include "fern/render/renderer.hpp"
#include "fern/render/camera.hpp"
#include "fern/core/core.hpp"
#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <algorithm>

namespace fern {

Renderer::~Renderer() {
    Shutdown();
}

Result<void> Renderer::Initialize(i32 width, i32 height) {
    viewport_width_ = width;
    viewport_height_ = height;

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        return fern::VoidErrorResult(fern::ErrorCode::GLContextCreationFailed, "Failed to initialize GLAD");
    }

    FERN_LOG_INFO("Render", "OpenGL Version: {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    FERN_LOG_INFO("Render", "GLSL Version: {}", reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION)));
    FERN_LOG_INFO("Render", "Vendor: {}", reinterpret_cast<const char*>(glGetString(GL_VENDOR)));
    FERN_LOG_INFO("Render", "Renderer: {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

    // Enable default states
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Create debug shader
    auto debug_shader_result = CreateDebugShader();
    if (!debug_shader_result) {
        return debug_shader_result;
    }
    debug_shader_ = debug_shader_result.value();

    // Create debug VAO/VBO
    glGenVertexArrays(1, &debug_vao_);
    glGenBuffers(1, &debug_vbo_);
    glBindVertexArray(debug_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, debug_vbo_);
    glBufferData(GL_ARRAY_BUFFER, 1024 * sizeof(DebugDrawCmd), nullptr, GL_DYNAMIC_DRAW);
    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(DebugDrawCmd), (void*)offsetof(DebugDrawCmd, start));
    // Color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(DebugDrawCmd), (void*)offsetof(DebugDrawCmd, color));
    // Type/thickness/radius
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(DebugDrawCmd), (void*)offsetof(DebugDrawCmd, type));
    glBindVertexArray(0);

    FERN_LOG_INFO("Render", "Renderer initialized ({}x{})", width, height);
    return {};
}

void Renderer::Shutdown() {
    if (debug_vao_) {
        glDeleteVertexArrays(1, &debug_vao_);
        debug_vao_ = 0;
    }
    if (debug_vbo_) {
        glDeleteBuffers(1, &debug_vbo_);
        debug_vbo_ = 0;
    }
    if (debug_shader_) {
        glDeleteProgram(debug_shader_);
        debug_shader_ = 0;
    }
    draw_calls_.clear();
    debug_commands_.clear();
    FERN_LOG_INFO("Render", "Renderer shutdown");
}

void Renderer::BeginFrame(const Camera& camera) {
    current_camera_ = camera;
    ResetStats();

    glViewport(viewport_x_, viewport_y_, viewport_width_, viewport_height_);
    glClearColor(clear_color_.r, clear_color_.g, clear_color_.b, clear_color_.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Reset state
    depth_test_enabled_ = true;
    cull_face_enabled_ = true;
    blend_enabled_ = true;
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(blend_src_, blend_dst_);
}

void Renderer::EndFrame() {
    FlushDrawCalls();
    RenderDebugGeometry();
}

void Renderer::SetViewport(i32 x, i32 y, i32 width, i32 height) {
    viewport_x_ = x;
    viewport_y_ = y;
    viewport_width_ = width;
    viewport_height_ = height;
}

void Renderer::DrawMesh(u32 vao, u32 index_count, u32 shader_id, const glm::mat4& model,
                        RenderLayer layer, u32 texture_id, bool depth_test, bool blend) {
    DrawCall call;
    call.vao = vao;
    call.index_count = index_count;
    call.shader_id = shader_id;
    call.model = model;
    call.layer = layer;
    call.texture_id = texture_id;
    call.depth_test = depth_test;
    call.blend = blend;
    call.primitive = PrimitiveType::Triangles;
    SubmitDrawCall(call);
}

void Renderer::SubmitDrawCall(const DrawCall& call) {
    draw_calls_.push_back(call);
}

void Renderer::DrawDebugLine(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color, f32 thickness) {
    DebugDrawCmd cmd;
    cmd.type = DebugDrawCmd::Type::Line;
    cmd.start = start;
    cmd.end = end;
    cmd.color = color;
    cmd.thickness = thickness;
    debug_commands_.push_back(cmd);
}

void Renderer::DrawDebugBox(const glm::vec3& center, const glm::vec3& half_extents, const glm::vec4& color, f32 thickness) {
    DebugDrawCmd cmd;
    cmd.type = DebugDrawCmd::Type::Box;
    cmd.start = center;
    cmd.end = half_extents;
    cmd.color = color;
    cmd.thickness = thickness;
    debug_commands_.push_back(cmd);
}

void Renderer::DrawDebugSphere(const glm::vec3& center, f32 radius, const glm::vec4& color, f32 thickness) {
    DebugDrawCmd cmd;
    cmd.type = DebugDrawCmd::Type::Sphere;
    cmd.start = center;
    cmd.radius = radius;
    cmd.color = color;
    cmd.thickness = thickness;
    debug_commands_.push_back(cmd);
}

void Renderer::DrawDebugCross(const glm::vec3& center, f32 size, const glm::vec4& color, f32 thickness) {
    DebugDrawCmd cmd;
    cmd.type = DebugDrawCmd::Type::Cross;
    cmd.start = center;
    cmd.radius = size;
    cmd.color = color;
    cmd.thickness = thickness;
    debug_commands_.push_back(cmd);
}

void Renderer::FlushDrawCalls() {
    if (draw_calls_.empty()) return;

    // Sort by layer, then shader, then texture
    std::sort(draw_calls_.begin(), draw_calls_.end(),
        [](const DrawCall& a, const DrawCall& b) {
            if (a.layer != b.layer) return static_cast<u16>(a.layer) < static_cast<u16>(b.layer);
            if (a.shader_id != b.shader_id) return a.shader_id < b.shader_id;
            return a.texture_id < b.texture_id;
        });

    u32 current_shader = 0;
    u32 current_texture = 0;
    u32 current_vao = 0;
    bool current_depth = true;
    bool current_blend = false;

    for (const auto& call : draw_calls_) {
        // Bind shader
        if (call.shader_id != current_shader) {
            glUseProgram(call.shader_id);
            current_shader = call.shader_id;
            stats_.shader_binds++;

            // Set view-projection matrix
            auto view_proj = current_camera_.GetViewProjectionMatrix();
            i32 vp_loc = glGetUniformLocation(call.shader_id, "uViewProjection");
            if (vp_loc >= 0) {
                glUniformMatrix4fv(vp_loc, 1, GL_FALSE, &view_proj[0][0]);
            }
        }

        // Bind texture
        if (call.texture_id != current_texture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, call.texture_id);
            current_texture = call.texture_id;
            stats_.texture_binds++;
        }

        // Bind VAO
        if (call.vao != current_vao) {
            glBindVertexArray(call.vao);
            current_vao = call.vao;
        }

        // Depth test
        if (call.depth_test != current_depth) {
            current_depth = call.depth_test;
            if (current_depth) glEnable(GL_DEPTH_TEST);
            else glDisable(GL_DEPTH_TEST);
        }

        // Blend
        if (call.blend != current_blend) {
            current_blend = call.blend;
            if (current_blend) glEnable(GL_BLEND);
            else glDisable(GL_BLEND);
        }

        // Set model matrix
        i32 model_loc = glGetUniformLocation(call.shader_id, "uModel");
        if (model_loc >= 0) {
            glUniformMatrix4fv(model_loc, 1, GL_FALSE, &call.model[0][0]);
        }

        // Draw
        GLenum primitive = (call.primitive == PrimitiveType::Lines) ? GL_LINES :
                          (call.primitive == PrimitiveType::Points) ? GL_POINTS : GL_TRIANGLES;

        if (call.index_count > 0) {
            glDrawElements(primitive, call.index_count, GL_UNSIGNED_INT, nullptr);
            stats_.triangles += call.index_count / 3;
        } else {
            glDrawArrays(primitive, 0, call.vertex_count);
            stats_.triangles += call.vertex_count / 3;
        }

        stats_.draw_calls++;
        stats_.vertices += call.vertex_count > 0 ? call.vertex_count : call.index_count;
    }

    draw_calls_.clear();
}

void Renderer::RenderDebugGeometry() {
    if (debug_commands_.empty()) return;

    glUseProgram(debug_shader_);
    auto view_proj = current_camera_.GetViewProjectionMatrix();
    i32 vp_loc = glGetUniformLocation(debug_shader_, "uViewProjection");
    if (vp_loc >= 0) {
        glUniformMatrix4fv(vp_loc, 1, GL_FALSE, &view_proj[0][0]);
    }

    glBindVertexArray(debug_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, debug_vbo_);

    // Update buffer
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    debug_commands_.size() * sizeof(DebugDrawCmd),
                    debug_commands_.data());

    // Draw each command (simplified - in production use instancing)
    for (const auto& cmd : debug_commands_) {
        // For simplicity, draw as lines
        glLineWidth(cmd.thickness);
        glDrawArrays(GL_LINES, 0, 2); // Placeholder
    }

    glLineWidth(1.0f);
    glBindVertexArray(0);
    debug_commands_.clear();
}

void Renderer::SetBlendMode(bool enabled, GLenum src, GLenum dst) {
    blend_enabled_ = enabled;
    blend_src_ = src;
    blend_dst_ = dst;
    if (enabled) {
        glEnable(GL_BLEND);
        glBlendFunc(src, dst);
    } else {
        glDisable(GL_BLEND);
    }
}

Result<u32> Renderer::CompileShader(GLenum type, std::string_view source) {
    u32 shader = glCreateShader(type);
    const char* src = source.data();
    GLint len = static_cast<GLint>(source.size());
    glShaderSource(shader, 1, &src, &len);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint log_len;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
        std::string log(log_len, '\0');
        glGetShaderInfoLog(shader, log_len, nullptr, log.data());
        glDeleteShader(shader);
        FERN_LOG_ERROR("Render", "Shader compile failed: {}", log.c_str());
        return fern::ErrorResult<u32>(fern::ErrorCode::ShaderCompileFailed, log);
    }
    return shader;
}

Result<u32> Renderer::LinkProgram(u32 vert, u32 frag) {
    u32 program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint log_len;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_len);
        std::string log(log_len, '\0');
        glGetProgramInfoLog(program, log_len, nullptr, log.data());
        glDeleteProgram(program);
        FERN_LOG_ERROR("Render", "Shader link failed: {}", log.c_str());
        return fern::ErrorResult<u32>(fern::ErrorCode::ShaderLinkFailed, log);
    }
    return program;
}

Result<u32> Renderer::CreateDebugShader() {
    const char* vert_src = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec3 aParams; // type, thickness, radius

uniform mat4 uViewProjection;

out vec4 vColor;
flat out u32 vType;
out f32 vThickness;
out f32 vRadius;

void main() {
    vColor = aColor;
    vType = uint(aParams.x);
    vThickness = aParams.y;
    vRadius = aParams.z;
    gl_Position = uViewProjection * vec4(aPos, 1.0);
}
)";

    const char* frag_src = R"(
#version 330 core
in vec4 vColor;
flat in u32 vType;
in f32 vThickness;
in f32 vRadius;

out vec4 FragColor;

void main() {
    FragColor = vColor;
}
)";

    auto vert = CompileShader(GL_VERTEX_SHADER, vert_src);
    if (!vert) return vert;

    auto frag = CompileShader(GL_FRAGMENT_SHADER, frag_src);
    if (!frag) return frag;

    auto program = LinkProgram(vert.value(), frag.value());

    glDeleteShader(vert.value());
    glDeleteShader(frag.value());

    return program;
}

} // namespace fern