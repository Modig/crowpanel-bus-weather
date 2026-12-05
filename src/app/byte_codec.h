// byte_codec — tiny bounds-checked writer/reader for packing state into a
// fixed byte buffer (RTC memory). Little-endian, no padding, no pointers.
//
// The writer never overflows: once full it stops and reports !ok(). The
// reader never reads past the end: once out of data it returns zeros and
// reports !ok(), so a corrupt buffer can only produce a failed load.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace app {

class ByteWriter {
  public:
    ByteWriter(uint8_t* data, std::size_t capacity) : data_(data), capacity_(capacity) {}

    void u8(uint8_t v) { raw(&v, sizeof(v)); }
    void boolean(bool v) { u8(v ? 1 : 0); }
    void i32(int32_t v) { raw(&v, sizeof(v)); }
    void i64(int64_t v) { raw(&v, sizeof(v)); }
    void f32(float v) { raw(&v, sizeof(v)); }
    // Length-prefixed; strings longer than maxBytes are cut at a UTF-8
    // character boundary so a stored "å" is never split.
    void str(const std::string& s, std::size_t maxBytes = 255);

    bool ok() const { return ok_; }
    std::size_t size() const { return size_; }

  private:
    void raw(const void* p, std::size_t n);

    uint8_t* data_;
    std::size_t capacity_;
    std::size_t size_ = 0;
    bool ok_ = true;
};

class ByteReader {
  public:
    ByteReader(const uint8_t* data, std::size_t size) : data_(data), size_(size) {}

    uint8_t u8() { return read<uint8_t>(); }
    bool boolean() { return u8() != 0; }
    int32_t i32() { return read<int32_t>(); }
    int64_t i64() { return read<int64_t>(); }
    float f32() { return read<float>(); }
    std::string str();

    bool ok() const { return ok_; }

  private:
    template <typename T>
    T read() {
        T v{};
        if (pos_ + sizeof(T) > size_) {
            ok_ = false;
            return v;
        }
        std::memcpy(&v, data_ + pos_, sizeof(T));
        pos_ += sizeof(T);
        return v;
    }

    const uint8_t* data_;
    std::size_t size_;
    std::size_t pos_ = 0;
    bool ok_ = true;
};

// CRC-32 (IEEE), to detect a corrupt or stale RTC block.
uint32_t crc32(const uint8_t* data, std::size_t size);

}  // namespace app
