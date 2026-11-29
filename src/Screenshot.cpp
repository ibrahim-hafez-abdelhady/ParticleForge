// Screenshot.cpp
#include "Screenshot.h"
#include <glad/gl.h>
#include <cstdio>
#include <cstdint>
#include <vector>

static void writeU16(FILE* f, uint16_t v) { fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f); }
static void writeU32(FILE* f, uint32_t v) { for (int i = 0; i < 4; ++i) fputc((v >> (8 * i)) & 0xFF, f); }

bool saveScreenshotBMP(const std::string& fileName, int width, int height) {
    std::vector<unsigned char> pixels((size_t)width * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    FILE* f = std::fopen(fileName.c_str(), "wb");
    if (!f) return false;

    const int rowSize   = (width * 3 + 3) & ~3;   // BMP rows are padded to 4 bytes
    const int imageSize = rowSize * height;

    // File header (14 bytes)
    fputc('B', f); fputc('M', f);
    writeU32(f, 54 + imageSize);
    writeU32(f, 0);
    writeU32(f, 54);
    // Info header (40 bytes)
    writeU32(f, 40);
    writeU32(f, (uint32_t)width);
    writeU32(f, (uint32_t)height);   // positive height = rows stored bottom-up, same as OpenGL
    writeU16(f, 1);
    writeU16(f, 24);
    writeU32(f, 0);
    writeU32(f, (uint32_t)imageSize);
    writeU32(f, 2835); writeU32(f, 2835);
    writeU32(f, 0);    writeU32(f, 0);

    std::vector<unsigned char> row(rowSize, 0);
    for (int y = 0; y < height; ++y) {
        const unsigned char* src = &pixels[(size_t)y * width * 3];
        for (int x = 0; x < width; ++x) {          // BMP wants BGR order
            row[x * 3 + 0] = src[x * 3 + 2];
            row[x * 3 + 1] = src[x * 3 + 1];
            row[x * 3 + 2] = src[x * 3 + 0];
        }
        std::fwrite(row.data(), 1, rowSize, f);
    }
    std::fclose(f);
    return true;
}
