// png_writer — writes a Canvas as a 1-bit grayscale PNG with no external
// libraries: image data goes into uncompressed ("stored") deflate blocks,
// which every PNG viewer accepts. Files are ~27 KB per 792 × 272 screen.
#pragma once

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "ui/canvas/canvas.h"

namespace png {

inline uint32_t crc32(const uint8_t* data, std::size_t length, uint32_t crc = 0) {
    crc = ~crc;
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

inline void put32(std::vector<uint8_t>& out, uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        out.push_back(static_cast<uint8_t>(v >> shift));
    }
}

inline void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put32(out, static_cast<uint32_t>(data.size()));
    std::vector<uint8_t> body(type, type + 4);
    body.insert(body.end(), data.begin(), data.end());
    out.insert(out.end(), body.begin(), body.end());
    put32(out, crc32(body.data(), body.size()));
}

// PNG grayscale: bit 1 = white, so the canvas (bit 1 = black) is inverted.
inline bool write(const ui::Canvas& canvas, const std::string& path) {
    std::vector<uint8_t> raw;
    for (int y = 0; y < canvas.height(); ++y) {
        raw.push_back(0);  // filter type "none"
        for (int b = 0; b < canvas.bytesPerRow(); ++b) {
            raw.push_back(static_cast<uint8_t>(~canvas.buffer()[y * canvas.bytesPerRow() + b]));
        }
    }

    std::vector<uint8_t> zlib = {0x78, 0x01};
    constexpr std::size_t kMaxStored = 65535;
    for (std::size_t pos = 0; pos < raw.size() || pos == 0; pos += kMaxStored) {
        const std::size_t len = std::min(kMaxStored, raw.size() - pos);
        const bool last = pos + len >= raw.size();
        zlib.push_back(last ? 1 : 0);
        zlib.push_back(static_cast<uint8_t>(len));
        zlib.push_back(static_cast<uint8_t>(len >> 8));
        zlib.push_back(static_cast<uint8_t>(~len));
        zlib.push_back(static_cast<uint8_t>(~len >> 8));
        zlib.insert(zlib.end(), raw.begin() + pos, raw.begin() + pos + len);
        if (last) {
            break;
        }
    }
    uint32_t a = 1, b = 0;  // Adler-32
    for (uint8_t byte : raw) {
        a = (a + byte) % 65521;
        b = (b + a) % 65521;
    }
    put32(zlib, (b << 16) | a);

    std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<uint8_t> header;
    put32(header, static_cast<uint32_t>(canvas.width()));
    put32(header, static_cast<uint32_t>(canvas.height()));
    header.insert(header.end(), {1, 0, 0, 0, 0});  // 1 bit, grayscale, defaults
    chunk(out, "IHDR", header);
    chunk(out, "IDAT", zlib);
    chunk(out, "IEND", {});

    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
    return static_cast<bool>(file);
}

}  // namespace png
