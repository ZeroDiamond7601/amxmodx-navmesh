#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mapio {

enum class Kind { BSP, NAV };
enum class Origin { None, Memory, Logical, Explicit };

struct Source {
    Origin origin = Origin::None;
    std::string name;
    std::string path;
    std::string root;
    size_t bytes = 0;
    uint32_t version = 0;
    uint64_t fingerprint = 0;

    static constexpr const char* algorithm = "fnv1a64-v1";
    void identify(const uint8_t* data, size_t size, uint32_t format);
};

struct Policy {
    std::string gameRoot;
    bool allowCrossGame = false;
};

struct Input {
    Source source;
    std::vector<uint8_t> data;
    std::vector<std::string> attempts;
    std::string error;
    explicit operator bool() const { return error.empty() && !data.empty(); }
};

std::string canonicalRoot(const std::string& path);
bool sameName(const std::string& left, const std::string& right);
Input resolve(Kind kind, std::string name, const Policy& policy, const Source* partner = nullptr);
Input openFile(const std::string& path);

} // namespace mapio
