#include "map_source.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <new>

namespace mapio {
namespace fs = std::filesystem;

void Source::identify(const uint8_t* data, size_t size, uint32_t format) {
    bytes = size;
    version = format;
    fingerprint = 14695981039346656037ULL;
    for (size_t i = 0; i < size; ++i) {
        fingerprint ^= data[i];
        fingerprint *= 1099511628211ULL;
    }
}

namespace {
std::string key(std::string value) {
#ifdef _WIN32
    for (char& c : value)
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
#endif
    return value;
}

fs::path normalized(std::string name) {
    std::replace(name.begin(), name.end(), '\\', '/');
    return fs::path(name);
}

struct Selection {
    Input input;
    std::ifstream stream;
    std::vector<std::string> seen;

    bool consider(const fs::path& candidate, Origin origin, const Source* partner = nullptr) {
        std::error_code ec;
        auto file = fs::canonical(candidate, ec);
        if (ec || !fs::is_regular_file(file, ec)) {
            input.attempts.push_back(candidate.string() + ": " + (ec ? ec.message() : "not a file"));
            return false;
        }
        auto id = key(file.string());
        if (std::find(seen.begin(), seen.end(), id) != seen.end()) return false;
        seen.push_back(id);
        auto directory = file.parent_path();
        if (partner && !partner->path.empty() &&
            key(directory.string()) != key(fs::path(partner->path).parent_path().string())) {
            input.attempts.push_back(file.string() + ": outside partner directory");
            return false;
        }
        std::ifstream opened(file, std::ios::binary | std::ios::ate);
        if (!opened) {
            input.attempts.push_back(file.string() + ": open failed");
            return false;
        }
        if (stream.is_open()) {
            input.attempts.push_back(file.string() + ": competing source");
            input.error = "ambiguous map source";
            return true;
        }
        input.attempts.push_back(file.string() + ": selected");
        stream = std::move(opened);
        input.source.origin = origin;
        input.source.name = candidate.stem().string();
        input.source.path = file.string();
        input.source.root = (key(directory.filename().string()) == "maps" ?
            directory.parent_path() : directory).string();
        return true;
    }

    Input finish() {
        if (!stream.is_open()) input.error = "no eligible map file";
        if (!input.error.empty()) return std::move(input);
        const std::streamoff bytes = stream.tellg();
        // Bound input allocation before narrowing on 32-bit hosts.
        if (bytes <= 0 || bytes > 128 * 1024 * 1024) {
            input.error = "empty or oversized map file";
        } else {
            input.data.resize(static_cast<size_t>(bytes));
            stream.seekg(0);
            if (!stream.read(reinterpret_cast<char*>(input.data.data()), bytes))
                input.error = "short map read";
        }
        return std::move(input);
    }
};

Input failure(const char* message) {
    Input result;
    result.error = message;
    return result;
}
}

std::string canonicalRoot(const std::string& path) {
    std::error_code error;
    const auto root = fs::canonical(normalized(path), error);
    return error ? std::string() : root.string();
}

bool sameName(const std::string& left, const std::string& right) {
    return key(left) == key(right);
}

Input openFile(const std::string& path) try {
    Selection selected;
    selected.consider(normalized(path), Origin::Explicit);
    return selected.finish();
} catch (const fs::filesystem_error&) {
    return failure("invalid file path");
} catch (const std::bad_alloc&) {
    return failure("insufficient memory");
}

Input resolve(Kind kind, std::string name, const Policy& policy, const Source* partner) try {
    const bool inherited = name.empty();
    if (inherited) {
        if (kind != Kind::NAV || !partner || partner->name.empty())
            return failure("missing map context");
        name = partner->name;
    }
    if (name.size() >= 1024 || name.find('\0') != std::string::npos)
        return failure("invalid map name length");
    const auto path = normalized(name);
    const auto suffix = kind == Kind::BSP ? ".bsp" : ".nav";
    const bool exact = !inherited && (path.has_parent_path() || path.has_extension());
    if (inherited && path.has_parent_path()) return failure("invalid inherited name");
    if (exact && key(path.extension().string()) != suffix)
        return failure("wrong map extension");
    const auto logical = exact ? path.stem().string() : name;
    if (logical.empty() || logical == "." || logical == ".." || logical == suffix)
        return failure("invalid map name");
    if (partner && !partner->name.empty() && key(partner->name) != key(logical))
        partner = nullptr; // Standalone map switch. Publication drops the old partner.

    Selection selected;
    const auto* required = policy.allowCrossGame ? nullptr : partner;
    if (exact) {
        selected.consider(path, Origin::Explicit, required);
        return selected.finish();
    }
    auto tryDirectory = [&](const fs::path& dir) {
        return selected.consider(dir / (name + suffix), Origin::Logical, required);
    };
    if (partner && !partner->path.empty()) {
        if (tryDirectory(fs::path(partner->path).parent_path()) || required)
            return selected.finish();
    }
    const bool active = !policy.gameRoot.empty();
    auto root = active ? fs::absolute(normalized(policy.gameRoot)).lexically_normal() : fs::current_path();
    if (!root.has_filename() && root != root.root_path()) root = root.parent_path();
    if (active && tryDirectory(root / "maps")) return selected.finish();
    const auto base = active ? root.parent_path() : root;
    for (const char* game : {"cstrike", "czero", "valve"}) {
        if (tryDirectory(base / game / "maps") && (active || !selected.input.error.empty()))
            return selected.finish();
    }
    if (!active) tryDirectory(root / "maps");
    return selected.finish();
} catch (const fs::filesystem_error&) {
    return failure("invalid map path");
} catch (const std::bad_alloc&) {
    return failure("insufficient memory");
}

} // namespace mapio
