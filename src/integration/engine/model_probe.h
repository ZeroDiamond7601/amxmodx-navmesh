#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "amxxmodule.h"
#include "studio.h"

namespace feasibility {

// One registry per map. The host supplies operator-approved assets during
// precache. Sequence inspection alone does not certify an entire studio file.
class ModelProbe {
public:
    struct Profile {
        int model = 0;
        int idle = -1;
        int movement = -1, attack = -1, death = -1;
        bool attachment = false;
        const char* reason = "model unavailable";
        bool ready() const { return model > 0 && idle >= 0; }
        int sequence(bool moving) const {
            return moving && movement >= 0 ? movement : idle;
        }
    };

    explicit ModelProbe(const enginefuncs_t& engine) : engine(engine) {}
    void finishPrecache() { closed = true; }

    Profile prepare(const std::string& path, const std::vector<uint8_t>& bytes,
                    const std::string& idle, const std::string& movement) {
        Profile result;
        if (closed) return fail("precache closed");
        if (path.size() < 12 || path.size() >= 64 || path.compare(0, 7, "models/") ||
            path.compare(path.size() - 4, 4, ".mdl") || path.find("..") != std::string::npos ||
            path.find_first_of("\\:") != std::string::npos || path.find('\0') != std::string::npos)
            return fail("invalid model path");
        if (bytes.size() < sizeof(studiohdr_t)) return fail("missing or truncated model");
        studiohdr_t header{};
        std::memcpy(&header, bytes.data(), sizeof(header));
        if (std::memcmp(bytes.data(), "IDST", 4) || header.version != 10 ||
            header.length < static_cast<int>(sizeof(header)) ||
            static_cast<size_t>(header.length) > bytes.size()) return fail("invalid studio header");
        if (header.numseq <= 0 || header.numseq > MAXSTUDIOSEQUENCES ||
            header.seqindex < static_cast<int>(sizeof(header)) || header.seqindex > header.length ||
            static_cast<size_t>(header.numseq) >
                static_cast<size_t>(header.length - header.seqindex) / sizeof(mstudioseqdesc_t))
            return fail("invalid sequence directory");
        result.attachment = header.numattachments > 0 && header.attachmentindex >= static_cast<int>(sizeof(header)) &&
            header.attachmentindex <= header.length - static_cast<int>(sizeof(mstudioattachment_t));
        for (int i = 0; i < header.numseq; ++i) {
            mstudioseqdesc_t seq{};
            std::memcpy(&seq, bytes.data() + header.seqindex + i * sizeof(seq), sizeof(seq));
            if (!std::memchr(seq.label, 0, sizeof(seq.label)) || seq.numframes < 1 ||
                !std::isfinite(seq.fps) || seq.fps <= 0) continue;
            if (!std::strcmp(seq.label, "ref_shoot_carbine")) result.attack = i;
            if (!std::strcmp(seq.label, "death1") || !std::strcmp(seq.label, "diesimple")) result.death = i;
            if (!idle.empty() && idle == seq.label) result.idle = i;
            if (!movement.empty() && movement == seq.label) result.movement = i;
        }
        if (result.idle < 0) return fail("no usable idle sequence");
        if (!engine.pfnPrecacheModel) return fail("precache callback missing");
        auto existing = models.find(path);
        if (existing == models.end()) {
            // GoldSrc can retain this pointer until map teardown.
            existing = models.emplace(path, 0).first;
            existing->second = engine.pfnPrecacheModel(existing->first.c_str());
            if (existing->second <= 0) {
                models.erase(existing);
                return fail("engine rejected model");
            }
        }
        result.model = existing->second;
        result.reason = result.movement < 0 ? "idle fallback" : "";
        return result;
    }

private:
    static Profile fail(const char* reason) {
        Profile profile;
        profile.reason = reason;
        return profile;
    }
    const enginefuncs_t& engine;
    std::map<std::string, int> models;
    bool closed = false;
};

} // namespace feasibility
