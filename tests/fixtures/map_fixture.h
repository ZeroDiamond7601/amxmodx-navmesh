#pragma once

#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error( \
    std::string(__FILE__) + ":" + std::to_string(__LINE__) + " " #expr); } while (false)

namespace fixture {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

// Encode little-endian wire records independently of the project structs/writer.
inline void u16(Bytes& b, uint16_t v) {
    b.push_back(static_cast<uint8_t>(v));
    b.push_back(static_cast<uint8_t>(v >> 8));
}
inline void u32(Bytes& b, uint32_t v) {
    u16(b, static_cast<uint16_t>(v));
    u16(b, static_cast<uint16_t>(v >> 16));
}
inline void vec(Bytes& b, float x, float y, float z) {
    for (float v : {x, y, z}) {
        uint32_t bits;
        static_assert(sizeof(bits) == sizeof(v));
        std::memcpy(&bits, &v, sizeof(bits));
        u32(b, bits);
    }
}

inline Bytes bsp(const std::string& revision = "A") {
    // 15 lumps. Plane z=0 separates empty leaf 1 from solid leaf 0.
    Bytes lumps[15];
    const std::string entities = "{\n\"classname\" \"worldspawn\"\n\"message\" \"" +
        revision + "\"\n}\n{\n\"classname\" \"func_wall\"\n\"model\" \"*1\"\n}\n";
    lumps[0].assign(entities.begin(), entities.end());
    lumps[0].push_back(0);
    vec(lumps[1], 0, 0, 1);
    u32(lumps[1], 0);
    u32(lumps[1], 2);
    u32(lumps[5], 0);
    u16(lumps[5], 0xfffe);
    u16(lumps[5], 0xffff);
    auto bounds = [](Bytes& b) {
        for (int i = 0; i < 3; ++i) u16(b, 0xff00);
        for (int i = 0; i < 3; ++i) u16(b, 256);
    };
    bounds(lumps[5]);
    u32(lumps[5], 0);
    u32(lumps[9], 0);
    u16(lumps[9], 0xffff); // terminal contents, not leaf indices
    u16(lumps[9], 0xfffe);
    for (int contents : {-2, -1}) {
        u32(lumps[10], contents);
        u32(lumps[10], 0xffffffff);
        bounds(lumps[10]);
        u32(lumps[10], 0);
        u32(lumps[10], 0);
    }
    for (int radius : {256, 16}) {
        vec(lumps[14], -radius, -radius, -radius);
        vec(lumps[14], radius, radius, radius);
        vec(lumps[14], 0, 0, 0);
        for (int i = 0; i < 4; ++i) u32(lumps[14], 0);
        u32(lumps[14], 1);
        u32(lumps[14], 0);
        u32(lumps[14], 0);
    }
    Bytes b;
    u32(b, 30);
    uint32_t offset = 124;
    for (const auto& lump : lumps) {
        u32(b, offset);
        u32(b, static_cast<uint32_t>(lump.size()));
        offset += (static_cast<uint32_t>(lump.size()) + 3u) & ~3u;
    }
    for (const auto& lump : lumps) {
        b.insert(b.end(), lump.begin(), lump.end());
        while (b.size() % 4) b.push_back(0);
    }
    CHECK(b.size() == offset);
    return b;
}

inline Bytes nav(unsigned version, uint32_t bspSize, bool tactical = false) {
    Bytes b;
    u32(b, 0xfeedface);
    u32(b, version);
    u32(b, bspSize);
    if (version == 5) {
        u16(b, 1);
        u16(b, 5);
        b.insert(b.end(), {'Y','a','r','d',0});
    }
    u32(b, 2);
    CHECK(b.size() == (version == 5 ? 25 : 16));
    for (int i = 0; i < 2; ++i) {
        u32(b, i ? 42 : 7);
        b.push_back(0);
        vec(b, i * 64, 0, 0);
        vec(b, i * 64 + 64, 64, 0);
        u32(b, 0);
        u32(b, 0);
        for (int d = 0; d < 4; ++d) {
            const bool connected = d == (i ? 3 : 1);
            u32(b, connected);
            if (connected) u32(b, i ? 7 : 42);
        }
        const bool extra = tactical && i == 0;
        b.push_back(extra);
        if (extra) {
            u32(b, 101);
            vec(b, 12, 24, 0);
            b.push_back(1);
        }
        b.push_back(extra);
        if (extra) {
            u32(b, 7); u32(b, 42); b.push_back(3);
            u32(b, 42); b.push_back(1);
        }
        u32(b, extra);
        if (extra) {
            u32(b, 42); b.push_back(3);
            u32(b, 42); b.push_back(1);
            b.push_back(1); u32(b, 101); b.push_back(128);
        }
        if (version == 5) u16(b, 1);
    }
    return b;
}

// Every invocation owns a fresh temporary working directory, including in parallel CTest.
struct Sandbox {
    const fs::path original = fs::current_path();
    const fs::path root = fs::temp_directory_path() /
        ("navmesh-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Sandbox() {
        CHECK(fs::create_directory(root));
        fs::current_path(root);
    }
    ~Sandbox() {
        std::error_code ec;
        fs::current_path(original, ec);
        if (!ec) fs::remove_all(root, ec);
    }
    void write(const fs::path& path, const Bytes& data) const {
        fs::create_directories(path.parent_path());
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        file.close();
        CHECK(file.good());
    }
};
} // namespace fixture
