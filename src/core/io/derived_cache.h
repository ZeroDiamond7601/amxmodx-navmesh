#pragma once

#include <string>
#include <vector>
#include <cstdint>

class NavMesh;

namespace mapio {
struct CacheResult {
    std::vector<uint32_t> ids;
    std::vector<uint32_t> degrees;
    std::string report;
};

// Optional schema trial. Neither section is trusted as primary geometry.
CacheResult prepareCache(const NavMesh& mesh, const std::string& directory) noexcept;
}
