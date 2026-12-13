#pragma once
#include <glad/glad.h> 
#include "stb_image.h"
#include <string>
#include <unordered_map>
#include <iostream>
#include <filesystem>


class TextureCache {

	static inline GLuint defaultTextureID = 0;
public:
    static inline std::unordered_map<std::string, GLuint> cache;
    static inline std::unordered_map<std::string, std::filesystem::file_time_type> lastWriteTimes;

    static GLuint GetDefaultTexture()
    {
        if (defaultTextureID != 0)
        {
			return defaultTextureID;
        }
        unsigned char checkPixels[] = {
         255, 255, 255,   100,   100,   100,
         100,   100,   100, 255, 255, 255
        };

        glGenTextures(1, &defaultTextureID);
        glBindTexture(GL_TEXTURE_2D, defaultTextureID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, checkPixels);
        glBindTexture(GL_TEXTURE_2D, 0);
        return defaultTextureID;
    }
    static GLuint GetTexture(const std::string& filepath) 
    {
        if (filepath.empty()) return GetDefaultTexture();

        auto it = cache.find(filepath);
        if (it != cache.end())
        {
            return it->second;
        }

        stbi_set_flip_vertically_on_load(true); 
        int width = 0, height = 0, channels = 0;
        unsigned char* pixels = stbi_load(filepath.c_str(), &width, &height, &channels, 4);

        if (!pixels) 
        {
            std::cerr << "Failed to load texture: " << filepath << " (" << stbi_failure_reason() << ")\n";
            return 0;
        }

        GLuint texID = 0;
        glGenTextures(1, &texID);
        glBindTexture(GL_TEXTURE_2D, texID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glGenerateMipmap(GL_TEXTURE_2D);

        stbi_image_free(pixels);
        glBindTexture(GL_TEXTURE_2D, 0);

        cache[filepath] = texID;
        lastWriteTimes[filepath] = std::filesystem::last_write_time(filepath);
        return texID;
    }

    static void Clear() 
    {
        for (auto& [path, id] : cache) 
        {
            glDeleteTextures(1, &id);
        }
        cache.clear();
    }
};