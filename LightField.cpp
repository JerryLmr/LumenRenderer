#include "LightField.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include "global.hpp"

namespace {
// Version 1: little-endian uint32 fields and IEEE-754 float32 RGB triples.
const char magic[8] = {'L', 'U', 'M', 'E', 'N', 'L', 'F', '\0'};
const uint64_t headerBytes = 32;
const uint64_t maxPixels = 512ull * 1024 * 1024 / 12;
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "Light fields require IEEE-754 float32");

void writeWord(std::ostream& out, uint32_t value)
{
    for (int i = 0; i < 4; ++i)
        out.put(static_cast<char>((value >> (8 * i)) & 255));
}

uint32_t readWord(std::istream& in)
{
    uint32_t value = 0;
    for (int i = 0; i < 4; ++i) {
        int byte = in.get();
        if (byte == EOF)
            throw std::runtime_error("Truncated light field");
        value |= uint32_t(byte) << (8 * i);
    }
    return value;
}

uint32_t floatBits(float value)
{
    uint32_t bits;
    std::memcpy(&bits, &value, 4);
    return bits;
}

float readFloat(std::istream& in)
{
    uint32_t bits = readWord(in);
    float value;
    std::memcpy(&value, &bits, 4);
    return value;
}

size_t pixelCount(const LightField& field)
{
    if (field.width <= 0 || field.height <= 0 || field.gridSize <= 0 ||
        !std::isfinite(field.spacing) || field.spacing < 0 ||
        !std::isfinite(field.fov) || field.fov <= 0 || field.fov >= 180)
        throw std::runtime_error("Invalid light field metadata");
    uint64_t count = 1;
    for (int dimension : {field.width, field.height, field.gridSize, field.gridSize}) {
        if (uint64_t(dimension) > maxPixels / count)
            throw std::runtime_error("Light field exceeds 512 MiB limit");
        count *= dimension;
    }
    return static_cast<size_t>(count);
}

void validatePixel(const Vector3f& pixel)
{
    if (!std::isfinite(pixel.x) || !std::isfinite(pixel.y) || !std::isfinite(pixel.z))
        throw std::runtime_error("Non-finite light field RGB value");
}
}

void saveLightField(const std::string& filename, const LightField& field)
{
    if (field.pixels.size() != pixelCount(field))
        throw std::runtime_error("Invalid light field buffer size");
    for (const auto& pixel : field.pixels)
        validatePixel(pixel);
    std::ofstream out(filename, std::ios::binary);
    out.write(magic, sizeof(magic));
    writeWord(out, 1);
    writeWord(out, field.width);
    writeWord(out, field.height);
    writeWord(out, field.gridSize);
    writeWord(out, floatBits(field.spacing));
    writeWord(out, floatBits(field.fov));
    for (const auto& pixel : field.pixels) {
        writeWord(out, floatBits(pixel.x));
        writeWord(out, floatBits(pixel.y));
        writeWord(out, floatBits(pixel.z));
    }
    out.close();
    if (!out)
        throw std::runtime_error("Cannot save light field: " + filename);
}

LightField loadLightField(const std::string& filename)
{
    std::ifstream in(filename, std::ios::binary | std::ios::ate);
    if (!in)
        throw std::runtime_error("Cannot open light field: " + filename);
    const auto fileBytes = in.tellg();
    in.seekg(0);
    char signature[8];
    if (!in.read(signature, sizeof(signature)) ||
        std::memcmp(signature, magic, sizeof(magic)) != 0 || readWord(in) != 1)
        throw std::runtime_error("Invalid light field signature or version");
    LightField field{};
    uint32_t dimensions[3] = {readWord(in), readWord(in), readWord(in)};
    for (uint32_t dimension : dimensions)
        if (dimension > uint32_t(std::numeric_limits<int>::max()))
            throw std::runtime_error("Invalid light field dimensions");
    field.width = dimensions[0];
    field.height = dimensions[1];
    field.gridSize = dimensions[2];
    field.spacing = readFloat(in);
    field.fov = readFloat(in);
    const size_t count = pixelCount(field);
    if (fileBytes != static_cast<std::streamoff>(headerBytes + count * 12ull))
        throw std::runtime_error("Light field file size does not match metadata");
    field.pixels.resize(count);
    for (auto& pixel : field.pixels) {
        pixel.x = readFloat(in);
        pixel.y = readFloat(in);
        pixel.z = readFloat(in);
        validatePixel(pixel);
    }
    return field;
}

void savePPM(const std::string& filename, int width, int height,
             const Vector3f* pixels)
{
    std::ofstream out(filename, std::ios::binary);
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (size_t i = 0; i < size_t(width) * height; ++i) {
        for (float channel : {pixels[i].x, pixels[i].y, pixels[i].z})
            out.put(static_cast<unsigned char>(255 * std::pow(clamp(0, 1, channel), 0.6f)));
    }
    out.close();
    if (!out)
        throw std::runtime_error("Cannot save PPM: " + filename);
}
