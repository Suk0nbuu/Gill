#include "render/texture/texture.hpp"
#include <glad/gl.h>
#include <iostream>
#include "stb_image.h"
namespace gill {
    Texture::Texture(const std::string& path) {
        stbi_set_flip_vertically_on_load(true); // GL expects (0,0) at bottom-left; most images are top-left
        unsigned char* data = stbi_load(path.c_str(), &m_width, &m_height, &m_channels, 0);
        if (!data) {
            std::cerr << "Failed to load texture: " << path << std::endl;
            return;
        }

        GLenum format = (m_channels == 4) ? GL_RGBA : (m_channels == 3) ? GL_RGB : GL_RED;

        glGenTextures(1, &m_ID);
        glBindTexture(GL_TEXTURE_2D, m_ID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, m_width, m_height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    Texture::~Texture() {
        if (m_ID != 0) glDeleteTextures(1, &m_ID);
    }

    Texture::Texture(Texture&& other) noexcept
        : m_ID(other.m_ID), m_width(other.m_width), m_height(other.m_height), m_channels(other.m_channels) {
        other.m_ID = 0;
    }

    Texture& Texture::operator=(Texture&& other) noexcept {
        if (this != &other) {
            if (m_ID != 0) glDeleteTextures(1, &m_ID);
            m_ID = other.m_ID; m_width = other.m_width; m_height = other.m_height; m_channels = other.m_channels;
            other.m_ID = 0;
        }
        return *this;
    }

    void Texture::Bind(unsigned int unit) const {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, m_ID);
    }
}