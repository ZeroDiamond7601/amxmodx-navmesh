#include "derived_cache.h"
#include "../../nav/nav_file.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace mapio {
namespace {
namespace fs = std::filesystem;
using Words = std::vector<uint32_t>;
constexpr uint32_t header = 8, record = 8, first = header + 2 * record;
constexpr uint32_t magic = 0x31434d4e; // NMC1, little-endian 32-bit hosts
uint32_t checksum(const uint32_t* words, size_t length) {
    uint32_t value = 2166136261u;
    for (size_t i = 0; i < length; ++i) value = (value ^ words[i]) * 16777619u;
    return value;
}

bool replace(const fs::path& path, const Words& data) {
#ifdef _WIN32
    const auto pid = GetCurrentProcessId();
#else
    const auto pid = getpid();
#endif
    auto temp = path;
    temp += "." + std::to_string(pid) + "." +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".tmp";
    std::ofstream file(temp, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(data.data()), data.size() * 4);
    file.close();
    std::error_code error;
    if (file) {
#ifdef _WIN32
        if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return true;
#else
        fs::rename(temp, path, error);
        if (!error) return true;
#endif
    }
    fs::remove(temp, error);
    return false;
}
}

CacheResult prepareCache(const NavMesh& mesh, const std::string& directory) noexcept try {
    using namespace std::chrono;
    const auto start = steady_clock::now();
    const auto count = mesh.GetAreaCount();
    if (directory.empty() || !mesh.IsLoaded() || !count || count > 65536) return {{}, {}, "off"};
    const auto hash = mesh.GetSource().fingerprint;
    const auto path = fs::path(directory) / (std::to_string(hash) + ".nmc");
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) return {{}, {}, "directory unavailable"};
    Words file(first + 2 * count, 0);
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    const bool found = !!in;
    bool valid = found && in.tellg() == static_cast<std::streamoff>(file.size() * 4);
    if (valid) {
        in.seekg(0);
        valid = !!in.read(reinterpret_cast<char*>(file.data()), file.size() * 4);
    }
    in.close();
    // Fixed directory. Validate all offsets and sizes before any section access.
    const Words prefix{magic, 1, 0x01020304, 1, 2, static_cast<uint32_t>(count),
                       static_cast<uint32_t>(file.size())};
    valid = valid && std::equal(prefix.begin(), prefix.end(), file.begin()) &&
            file[7] == checksum(file.data() + header, 2 * record);
    for (unsigned s = 0; s < 2; ++s) {
        const auto* d = file.data() + header + record * s;
        valid = valid && d[0] == s+1 && d[4] == first + count*s && d[5] == count;
    }
    std::copy(prefix.begin(), prefix.end(), file.begin());
    CacheResult result;
    bool rewrite = false;
    for (unsigned s = 0; s < 2; ++s) {
        const auto sectionStart = steady_clock::now();
        auto* d = file.data() + header + s * record;
        auto* payload = file.data() + first + s * count;
        auto& decoded = s ? result.degrees : result.ids;
        const bool current = valid && d[1] == 1 && d[2] == static_cast<uint32_t>(hash) &&
            d[3] == static_cast<uint32_t>(hash >> 32) && d[6] == 1;
        bool hit = current && checksum(payload, count) == d[7];
        auto expected = [&](size_t i) {
            auto* area = mesh.GetArea(i);
            if (!s) return area->GetID();
            uint32_t degree = 0;
            for (int dir = 0; dir < 4; ++dir)
                degree += static_cast<uint32_t>(area->GetAdjacentList(static_cast<NavDirType>(dir)).size());
            return degree;
        };
        for (size_t i = 0; hit && i < count; ++i) hit = payload[i] == expected(i);
        if (!hit) {
            rewrite = true;
            for (size_t i = 0; i < count; ++i) payload[i] = expected(i);
            d[0] = s+1; d[1] = 1; d[2] = static_cast<uint32_t>(hash); d[3] = static_cast<uint32_t>(hash >> 32);
            d[4] = static_cast<uint32_t>(first + s*count); d[5] = static_cast<uint32_t>(count);
            d[6] = 1; d[7] = checksum(payload, count);
        }
        decoded.assign(payload, payload + count);
        result.report += s ? " degrees=" : "ids=";
        result.report += hit ? "hit" : !found ? "cold-rebuilt" : !valid ? "directory-rebuilt" :
                         !current ? "stale-rebuilt" : "corrupt-rebuilt";
        result.report += "/" + std::to_string(count*4) + "B/" +
            std::to_string(duration_cast<microseconds>(steady_clock::now()-sectionStart).count()) + "us";
    }
    file[7] = checksum(file.data() + header, 2 * record);
    if (rewrite && !replace(path, file)) result.report += " write-failed";
    result.report += " total=" + std::to_string(duration_cast<microseconds>(steady_clock::now()-start).count()) + "us";
    return result;
} catch (...) {
    return {};
}
} // namespace mapio
