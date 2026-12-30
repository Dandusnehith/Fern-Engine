#include "fern/render/renderer.hpp"
#include "fern/core/core.hpp"
#include <glad/glad.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace fern {

Texture::~Texture() {
    if (id_) {
        glDeleteTextures(1, &id_);
        id_ = 0;
    }
}

Texture::Texture(Texture&& other) noexcept
    : id_(other.id_), width_(other.width_), height_(other.height_), format_(other.format_) {
    other.id_ = 0;
    other.width_ = 0;
    other.height_ = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        if (id_) glDeleteTextures(1, &id_);
        id_ = other.id_;
        width_ = other.width_;
        height_ = other.height_;
        format_ = other.format_;
        other.id_ = 0;
        other.width_ = 0;
        other.height_ = 0;
    }
    return *this;
}

Result<void> Texture::LoadFromFile(std::string_view path, bool srgb) {
    int w, h, channels;
    stbi_uc* data = stbi_load(path.data(), &w, &h, &channels, 4);
    if (!data) {
        return fern::VoidErrorResult(fern::ErrorCode::TextureLoadFailed,
            std::format("Failed to load texture: {} - {}", path, stbi_failure_reason()));
    }

    auto result = LoadFromMemory(data, static_cast<usize>(w * h * 4), w, h, srgb);
    stbi_image_free(data);

    if (!result) return result;

    FERN_LOG_DEBUG("Texture", "Loaded texture: {} ({}x{})", path, width_, height_);
    return {};
}

Result<void> Texture::LoadFromMemory(const u8* data, usize /*size*/, i32 width, i32 height, bool srgb) {
    if (id_) {
        glDeleteTextures(1, &id_);
        id_ = 0;
    }

    width_ = width;
    height_ = height;
    format_ = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;

    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);

    glTexImage2D(GL_TEXTURE_2D, 0, format_, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    FERN_LOG_DEBUG("Texture", "Created texture from memory: {}x{}", width, height);
    return {};
}

void Texture::CreateEmpty(i32 width, i32 height, GLenum format, GLenum type) {
    if (id_) {
        glDeleteTextures(1, &id_);
    }

    width_ = width;
    height_ = height;
    format_ = format;

    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, GL_RGBA, type, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_2D, 0);

    FERN_LOG_DEBUG("Texture", "Created empty texture: {}x{}", width, height);
}

void Texture::SetFilter(GLenum min_filter, GLenum mag_filter) {
    if (!id_) return;
    glBindTexture(GL_TEXTURE_2D, id_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag_filter);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::SetWrap(GLenum wrap_s, GLenum wrap_t) {
    if (!id_) return;
    glBindTexture(GL_TEXTURE_2D, id_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace fern