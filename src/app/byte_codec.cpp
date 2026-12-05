// byte_codec — see header.
#include "app/byte_codec.h"

#include <algorithm>

namespace app {
namespace {
constexpr std::size_t kMaxLengthPrefix = 255;
constexpr uint32_t kCrcPolynomial = 0xEDB88320u;

bool isUtf8Continuation(char c) {
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
}
}  // namespace

void ByteWriter::raw(const void* p, std::size_t n) {
    if (!ok_ || size_ + n > capacity_) {
        ok_ = false;
        return;
    }
    std::memcpy(data_ + size_, p, n);
    size_ += n;
}

void ByteWriter::str(const std::string& s, std::size_t maxBytes) {
    std::size_t length = std::min({s.size(), maxBytes, kMaxLengthPrefix});
    while (length > 0 && length < s.size() && isUtf8Continuation(s[length])) {
        --length;  // don't end in the middle of a multi-byte character
    }
    u8(static_cast<uint8_t>(length));
    raw(s.data(), length);
}

std::string ByteReader::str() {
    const std::size_t length = u8();
    if (!ok_ || pos_ + length > size_) {
        ok_ = false;
        return {};
    }
    std::string s(reinterpret_cast<const char*>(data_ + pos_), length);
    pos_ += length;
    return s;
}

uint32_t crc32(const uint8_t* data, std::size_t size) {
    uint32_t crc = ~0u;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (kCrcPolynomial & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

}  // namespace app
