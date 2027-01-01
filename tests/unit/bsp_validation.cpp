#include <algorithm>
#include "../fixtures/map_fixture.h"
#include "bsp/bsp_file.h"

using namespace fixture;

static void put(Bytes& b, size_t at, uint32_t value) {
    for (int i = 0; i < 4; ++i) b.at(at + i) = static_cast<uint8_t>(value >> (8 * i));
}

static size_t lump(Bytes& b, int index, const Bytes& data) {
    while (b.size() % 4) b.push_back(0);
    const size_t offset = b.size();
    put(b, 4 + index * 8, static_cast<uint32_t>(offset));
    put(b, 8 + index * 8, static_cast<uint32_t>(data.size()));
    b.insert(b.end(), data.begin(), data.end());
    return offset;
}

int main(int argc, char** argv) try {
    for (int i = 1; i < argc; ++i) {
        BSPFile local;
        if (!local.Load(argv[i])) {
            std::cerr << argv[i] << " " << local.LastError() << '\n';
            return 1;
        }
        auto input = mapio::openFile(argv[i]);
        BSPFile memory;
        CHECK(input && memory.LoadFromMemory(input.data.data(), input.data.size()));
        CHECK(memory.GetSource().fingerprint == local.GetSource().fingerprint);
        CHECK(memory.GetModelCount() == local.GetModelCount());
        CHECK(memory.GetLeafCount() == local.GetLeafCount());
        std::cout << local.GetMapName() << " models=" << local.GetModelCount()
                  << " leaves=" << local.GetLeafCount() << '\n';
    }
    if (argc > 1) return 0;
    Sandbox files;
    auto world = bsp();
    CHECK(world.size() == 448);
    BSPFile map;
    CHECK(map.LoadFromMemory(world.data(), world.size(), "stable"));
    const auto fingerprint = map.GetSource().fingerprint;
    auto reject = [&](const Bytes& bytes) {
        BSPFile fresh;
        CHECK(!fresh.LoadFromMemory(bytes.data(), bytes.size()));
        CHECK(!fresh.IsLoaded() && !fresh.GetModel(0) && fresh.GetEntityCount() == 0);
        const std::string reason = fresh.LastError();
        CHECK(!reason.empty());
        files.write("maps/bad.bsp", bytes);
        CHECK(!map.Load("maps/bad.bsp") && reason == map.LastError());
        CHECK(map.IsLoaded() && map.GetSource().fingerprint == fingerprint);
        CHECK(map.GetMapName() == "stable" && map.GetLeafIDAtPoint({0,0,1}) == 1);
    };
    reject(Bytes(world.begin(), world.end() - 1));
    auto invalid = [&](size_t offset, uint32_t value) {
        auto bad = world;
        put(bad, offset, value);
        reject(bad);
    };
    invalid(0, 29);
    invalid(4, 0xffffffff);
    invalid(8 + 8, 19); // partial plane
    invalid(4 + 8, 124); // overlap
    invalid(8 + 14 * 8, 0);
    invalid(212, 0x7fc00000);
    invalid(232, 1);
    invalid(236, 0xffff0000); // point cycle
    invalid(236, 0xfffffffd); // leaf 2
    invalid(260, 0xfffe0000); // clip cycle
    invalid(260, 0xfffeffef); // unknown terminal
    invalid(268, 0); // missing visibility
    invalid(284, 0x10000); // leaf marksurface range
    invalid(356, 1);
    invalid(360, 1);
    BSPFile moved;
    BSPFile candidate;
    CHECK(!moved.Publish(std::move(candidate)));
    CHECK(candidate.LoadFromMemory(world.data(), world.size()));
    CHECK(moved.Publish(std::move(candidate)));
    CHECK(!candidate.IsLoaded() && !candidate.GetModel(0) && moved.GetModel(1));
    auto broken = world;
    auto star = std::find(broken.begin(), broken.end(), '*');
    CHECK(star != broken.end());
    star[1] = '9';
    reject(broken);
    broken = world;
    broken[209] = ' ';
    auto brace = std::find(broken.begin() + 124, broken.begin() + 212, '}');
    CHECK(brace != broken.begin() + 212);
    *brace = ' ';
    reject(broken);

    broken = world;
    auto brush = std::find(broken.begin(), broken.end(), '*');
    brush[1] = 'x';
    reject(broken);

    auto shared = world;
    Bytes nodes(world.begin() + 232, world.begin() + 256);
    nodes.insert(nodes.end(), world.begin() + 232, world.begin() + 256);
    put(nodes, 4, 0x00010001);
    const auto tree = lump(shared, LUMP_NODES, nodes);
    BSPFile other;
    CHECK(other.LoadFromMemory(shared.data(), shared.size()));
    put(shared, tree + 28, 0xffff0000);
    reject(shared);

    // One externally textured triangle with a reversed edge.
    auto triangle = world;
    Bytes textures(48);
    put(textures, 0, 1);
    put(textures, 4, 8);
    textures[8] = 'A';
    put(textures, 24, 16);
    put(textures, 28, 16);
    const auto texture = lump(triangle, LUMP_TEXTURES, textures);
    const auto mapping = lump(triangle, LUMP_TEXINFO, Bytes(40));
    Bytes points;
    vec(points, 0, 0, 0); vec(points, 8, 0, 0); vec(points, 0, 8, 0);
    lump(triangle, LUMP_VERTICES, points);
    const auto edges = lump(triangle, LUMP_EDGES, {0,0,1,0, 2,0,1,0, 2,0,0,0});
    Bytes oriented;
    u32(oriented, 0); u32(oriented, 0xffffffff); u32(oriented, 2);
    const auto surface = lump(triangle, LUMP_SURFEDGES, oriented);
    Bytes face(20);
    put(face, 8, 3);
    put(face, 16, 0xffffffff);
    const auto polygon = lump(triangle, LUMP_FACES, face);
    CHECK(other.LoadFromMemory(triangle.data(), triangle.size()));
    CHECK(other.GetMiptex(0) && other.GetMiptex(0)->width == 16);
    for (const auto offset : {texture, texture + 4, texture + 32, mapping + 32,
                              edges, surface, polygon + 4, polygon + 16}) {
        auto bad = triangle;
        put(bad, offset, 0x80000000);
        reject(bad);
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
