#ifndef IMAGE_IO_H
#define IMAGE_IO_H

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

struct GrayImage {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;

    long long totalPixels() const {
        return static_cast<long long>(width) * static_cast<long long>(height);
    }
};

inline std::string getFileExtension(const std::string& path) {
    std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) {
        return "";
    }
    std::string ext = path.substr(dot + 1);
    for (char& c : ext) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return ext;
}

inline bool loadGrayscaleImage(const std::string& path, GrayImage& image) {
    int w = 0;
    int h = 0;
    int channels = 0;

    // Force 1 channel (8-bit grayscale, values 0..255)
    unsigned char* raw = stbi_load(path.c_str(), &w, &h, &channels, 1);
    if (!raw) {
        std::cerr << "Error: could not load image '" << path
                  << "' (" << stbi_failure_reason() << ")\n";
        return false;
    }

    image.width = w;
    image.height = h;
    long long count = image.totalPixels();
    image.pixels.assign(raw, raw + count);

    stbi_image_free(raw);
    return true;
}

inline bool savePGM(const std::string& path, const GrayImage& image) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }
    out << "P5\n" << image.width << " " << image.height << "\n255\n";
    out.write(reinterpret_cast<const char*>(image.pixels.data()), image.totalPixels());
    return static_cast<bool>(out);
}

inline bool saveGrayscaleImage(const std::string& path, const GrayImage& image) {
    if (image.width <= 0 || image.height <= 0 || image.pixels.empty()) {
        std::cerr << "Error: cannot save an empty image.\n";
        return false;
    }

    std::string ext = getFileExtension(path);
    int ok = 0;

    if (ext == "png") {
        ok = stbi_write_png(path.c_str(), image.width, image.height, 1,
                            image.pixels.data(), image.width);
    } else if (ext == "bmp") {
        ok = stbi_write_bmp(path.c_str(), image.width, image.height, 1,
                            image.pixels.data());
    } else if (ext == "jpg" || ext == "jpeg") {
        ok = stbi_write_jpg(path.c_str(), image.width, image.height, 1,
                            image.pixels.data(), 95);
    } else if (ext == "pgm") {
        ok = savePGM(path, image) ? 1 : 0;
    } else {
        // Default to PNG if extension is unknown
        ok = stbi_write_png(path.c_str(), image.width, image.height, 1,
                            image.pixels.data(), image.width);
    }

    if (!ok) {
        std::cerr << "Error: could not save image to '" << path << "'\n";
        return false;
    }
    return true;
}

#endif // IMAGE_IO_H
