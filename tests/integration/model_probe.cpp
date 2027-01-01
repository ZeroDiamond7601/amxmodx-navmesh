#include "../fixtures/map_fixture.h"
#include "integration/engine/model_probe.h"

#ifdef read
#undef read
#endif

using namespace fixture;
using feasibility::ModelProbe;
static int calls = 0;

static Bytes studio() {
    studiohdr_t header{};
    std::memcpy(&header.id, "IDST", 4);
    header.version = 10;
    header.numseq = 2;
    header.seqindex = sizeof(header);
    header.length = sizeof(header) + 2 * sizeof(mstudioseqdesc_t);
    Bytes bytes(header.length);
    std::memcpy(bytes.data(), &header, sizeof(header));
    mstudioseqdesc_t seq{};
    seq.fps = 30;
    seq.numframes = 10;
    std::strcpy(seq.label, "idle1");
    std::memcpy(bytes.data() + header.seqindex, &seq, sizeof(seq));
    std::strcpy(seq.label, "walk");
    std::memcpy(bytes.data() + header.seqindex + sizeof(seq), &seq, sizeof(seq));
    return bytes;
}

int main(int argc, char** argv) try {
    enginefuncs_t engine{};
    engine.pfnPrecacheModel = [](const char* path) {
        ++calls;
        return std::strcmp(path, "models/rejected.mdl") == 0 ? 0 : calls;
    };
    ModelProbe registry(engine);
    auto bytes = studio();
    const std::string path = "models/ordinary.mdl";
    CHECK(!registry.prepare(path, {}, "idle1", "walk").ready());
    auto truncated = bytes;
    truncated.pop_back();
    CHECK(!registry.prepare(path, truncated, "idle1", "walk").ready());
    auto malformed = bytes;
    std::memset(malformed.data() + offsetof(studiohdr_t, seqindex), 0xff, 4);
    CHECK(!registry.prepare(path, malformed, "idle1", "walk").ready());
    CHECK(!registry.prepare(path, bytes, "missing", "walk").ready());
    CHECK(!registry.prepare("models/../other.mdl", bytes, "idle1", "walk").ready());
    CHECK(calls == 0);
    auto ordinary = registry.prepare(path, bytes, "idle1", "walk");
    CHECK(ordinary.ready() && ordinary.sequence(false) == 0 && ordinary.sequence(true) == 1);
    auto fallback = registry.prepare(path, bytes, "idle1", "run");
    CHECK(calls == 1 && fallback.model == ordinary.model && fallback.sequence(true) == 0);
    CHECK(!registry.prepare("models/rejected.mdl", bytes, "idle1", "walk").ready());
    auto player = registry.prepare("models/player/test/test.mdl", bytes, "idle1", "walk");
    CHECK(player.ready() && player.model != ordinary.model && calls == 3);
    registry.finishPrecache();
    CHECK(!registry.prepare("models/late.mdl", bytes, "idle1", "walk").ready());
    CHECK(calls == 3 && ordinary.ready() && ordinary.sequence(true) == 1);
    ModelProbe next(engine);
    CHECK(next.prepare(path, bytes, "idle1", "walk").ready() && calls == 4);
    for (int i = 1; i < argc; ++i) {
        std::ifstream file(argv[i], std::ios::binary | std::ios::ate);
        CHECK(file && file.tellg() > 0 && file.tellg() <= 32 * 1024 * 1024);
        Bytes real(static_cast<size_t>(file.tellg()));
        file.seekg(0);
        CHECK(file.read(reinterpret_cast<char*>(real.data()), real.size()));
        auto profile = next.prepare("models/" + fs::path(argv[i]).filename().string(),
                                    real, "idle1", "walk");
        CHECK(profile.ready() && profile.movement >= 0);
        std::cout << fs::path(argv[i]).filename().string() << " idle=" << profile.idle
                  << " walk=" << profile.movement << '\n';
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
