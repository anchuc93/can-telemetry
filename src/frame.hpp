#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

// Wire format (14 bytes): id (4, big endian) | dlc (1) | data (8) | XOR checksum (1)
struct Frame {
    std::uint32_t id{};
    std::uint8_t dlc{};
    std::array<std::uint8_t, 8> data{};
};

constexpr std::size_t kWireSize = 14;
using Wire = std::array<std::uint8_t, kWireSize>;

inline std::uint8_t checksum(const Wire& w) {
    std::uint8_t c = 0;
    for (std::size_t i = 0; i + 1 < w.size(); ++i) c ^= w[i];
    return c;
}

inline Wire encode(const Frame& f) {
    Wire w{};
    for (int i = 0; i < 4; ++i) w[i] = static_cast<std::uint8_t>(f.id >> (24 - 8 * i));
    w[4] = f.dlc;
    for (int i = 0; i < 8; ++i) w[5 + i] = f.data[i];
    w[13] = checksum(w);
    return w;
}

// Returns nothing for corrupted or invalid frames.
inline std::optional<Frame> decode(const Wire& w) {
    if (w[13] != checksum(w) || w[4] > 8) return std::nullopt;
    Frame f;
    for (int i = 0; i < 4; ++i) f.id = (f.id << 8) | w[i];
    if (f.id > 0x1FFFFFFF) return std::nullopt;
    f.dlc = w[4];
    for (int i = 0; i < 8; ++i) f.data[i] = w[5 + i];
    return f;
}
