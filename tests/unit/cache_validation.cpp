#include "../fixtures/map_fixture.h"
#include "core/io/derived_cache.h"
#include "nav/nav_file.h"
using namespace fixture;

int main() try {
    Sandbox files;
    const auto data = nav(5, 448);
    NavMesh graph;
    CHECK(graph.LoadFromMemory(data.data(), data.size()));
    CHECK(mapio::prepareCache(graph, "").ids.empty());
    auto read = [&]() {
        auto result = mapio::prepareCache(graph, "cache");
        CHECK(result.ids == std::vector<uint32_t>({7,42}));
        CHECK(result.degrees == std::vector<uint32_t>({1,1}));
        CHECK(graph.GetAreaByID(7)->GetAdjacentList(NAV_DIR_EAST).at(0).area == graph.GetAreaByID(42));
        std::cout << result.report << '\n';
        return result.report;
    };
    CHECK(read().find("cold-rebuilt") != std::string::npos);
    CHECK(read().find("ids=hit") != std::string::npos);
    const auto path = fs::directory_iterator("cache")->path();
    auto damage = [&](size_t offset) {
        std::fstream f(path, std::ios::binary | std::ios::in | std::ios::out);
        f.seekp(offset);
        f.put(static_cast<char>(0xff));
        CHECK(f.good());
    };
    damage(96);
    auto partial = read();
    CHECK(partial.find("ids=corrupt-rebuilt") != std::string::npos);
    CHECK(partial.find("degrees=hit") != std::string::npos);
    damage(48);
    CHECK(read().find("directory-rebuilt") != std::string::npos);
    files.write(path, {1,2});
    CHECK(read().find("directory-rebuilt") != std::string::npos);
    files.write("cache/interrupted.tmp", {0});
    CHECK(read().find("degrees=hit") != std::string::npos);
    CHECK(mapio::prepareCache(graph, path.string()).ids.empty());
    const auto revision = nav(5, 449);
    CHECK(graph.LoadFromMemory(revision.data(), revision.size()));
    CHECK(read().find("cold-rebuilt") != std::string::npos);
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
