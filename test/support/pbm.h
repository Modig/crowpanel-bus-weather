// Test helper: read/write a Canvas as a binary PBM (P4) image — the same
// 1-bit layout the canvas uses internally — and print it as ASCII art.
#pragma once

#include <fstream>
#include <sstream>
#include <string>

#include "ui/canvas/canvas.h"

inline bool writePbm(const ui::Canvas& canvas, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << "P4\n" << canvas.width() << " " << canvas.height() << "\n";
    out.write(reinterpret_cast<const char*>(canvas.buffer().data()),
              static_cast<std::streamsize>(canvas.buffer().size()));
    return static_cast<bool>(out);
}

// Returns false if the file is missing or malformed.
inline bool readPbm(const std::string& path, ui::Canvas& canvas) {
    std::ifstream in(path, std::ios::binary);
    std::string magic;
    int width = 0;
    int height = 0;
    if (!(in >> magic >> width >> height) || magic != "P4") {
        return false;
    }
    in.get();  // single whitespace after the header
    canvas = ui::Canvas(width, height);
    for (int y = 0; y < height; ++y) {
        for (int byte = 0; byte < canvas.bytesPerRow(); ++byte) {
            const int value = in.get();
            if (value < 0) {
                return false;
            }
            for (int bit = 0; bit < 8; ++bit) {
                if (value & (0x80 >> bit)) {
                    canvas.setPixel(byte * 8 + bit, y, ui::Color::Black);
                }
            }
        }
    }
    return true;
}

inline std::string asciiArt(const ui::Canvas& c, int x, int y, int w, int h) {
    std::ostringstream out;
    for (int row = y; row < y + h; ++row) {
        for (int col = x; col < x + w; ++col) {
            out << (c.pixel(col, row) == ui::Color::Black ? '#' : '.');
        }
        out << '\n';
    }
    return out.str();
}
