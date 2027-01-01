#include "../fixtures/map_fixture.h"
#include "bsp/bsp_file.h"
#include "nav/nav_file.h"

using namespace fixture;

static void checkRecords() {
    const auto world = bsp();
    BSPFile map;
    CHECK(map.LoadFromMemory(world.data(), world.size()));
    CHECK(map.GetModelCount() == 2 && map.GetEntityCount() == 2);
    CHECK(map.GetLeafCount() == 2 && map.GetModel(1)->maxs.x == 16);
    CHECK(map.GetMapName().empty());
    CHECK(world.size() == bsp("B").size() && world != bsp("B"));
    const auto size = static_cast<uint32_t>(world.size());
    NavMesh mesh;
    for (auto version : {4u, 5u}) {
        for (auto recorded : {0u, size, size + 1}) {
            for (bool extra : {false, true}) {
                auto bytes = nav(version, recorded, extra);
                CHECK(bytes.size() == (version == 4 ? 142u : 155u) + (extra ? 47u : 0u));
                CHECK(mesh.LoadFromMemory(bytes.data(), bytes.size()));
                CHECK(mesh.GetBspSize() == recorded && mesh.GetVersion() == version);
                CHECK(mesh.GetAreaCount() == 2);
                auto* a = mesh.GetAreaByID(7);
                auto* b = mesh.GetAreaByID(42);
                CHECK(a && b && a != b);
                CHECK(a->GetAdjacentList(NAV_DIR_EAST).at(0).area == b);
                CHECK(b->GetAdjacentList(NAV_DIR_WEST).at(0).area == a);
                CHECK(a->GetPlaceName() == (version == 5 ? "Yard" : ""));
                CHECK(a->GetHidingSpots().size() == (extra ? 1u : 0u));
                if (extra) {
                    CHECK(a->GetHidingSpots().at(0).id == 101);
                    CHECK(a->GetApproachInfo().at(0).next == b);
                    CHECK(a->GetSpotEncounters().at(0).spotList.at(0).id == 101);
                }
                bytes.pop_back();
                CHECK(!mesh.LoadFromMemory(bytes.data(), bytes.size()));
                CHECK(mesh.IsLoaded() && mesh.GetAreaCount() == 2);
            }
        }
    }
    std::cout << "BSP v30 bytes=" << size << ", NAV v4/v5 size and tactical matrix passed\n";
}

static void checkSelection() {
    Sandbox files;
    BSPFile map;
    NavMesh mesh;
    const auto cs = bsp(), cz = bsp("Condition Zero");
    CHECK(cs.size() != cz.size());
    using namespace mapio;
    CHECK(!resolve(Kind::NAV, "", {}));
    CHECK(!resolve(Kind::BSP, "missing", {}));
    for (const std::string root : {"maps/", "cstrike/maps/", "czero/maps/"}) {
        const auto& world = root == "czero/maps/" ? cz : cs;
        files.write(root + "room.bsp", world);
        files.write(root + "room.nav", nav(5, static_cast<uint32_t>(world.size())));
        CHECK(mesh.Load(resolve(Kind::NAV, root + "room.nav", {})));
        CHECK(map.Load(resolve(Kind::BSP, root + "room.bsp", {}, &mesh.GetSource())));
        CHECK(map.GetMapName() == "room" && mesh.GetBspSize() == world.size());
        if (root == "maps/") CHECK(resolve(Kind::BSP, "room", {}));
    }
    CHECK(resolve(Kind::BSP, "room", {}).error == "ambiguous map source");
    const Policy active{(files.root / "cstrike").string()};
    const Policy other{(files.root / "czero").string()};
    fs::current_path(files.root / "maps");
    for (const auto& policy : {active, other}) {
        CHECK(map.Load(resolve(Kind::BSP, "room", policy)));
        CHECK(mesh.Load(resolve(Kind::NAV, "", policy, &map.GetSource())));
        CHECK(map.GetSource().root == policy.gameRoot && mesh.GetSource().root == policy.gameRoot);
        CHECK(map.GetSource().bytes == mesh.GetBspSize());
        CHECK(map.GetSource().version == 30 && mesh.GetSource().version == 5);
    }
    fs::current_path(files.root);
    files.write("maps/room.v2.bsp", cs);
    files.write("maps/room.v2.nav", nav(5, static_cast<uint32_t>(cs.size())));
    BSPFile named;
    CHECK(named.Load(resolve(Kind::BSP, "maps/room.v2.bsp", active)));
    CHECK(resolve(Kind::NAV, "", active, &named.GetSource()));
    CHECK(!resolve(Kind::BSP, "room.bsp", active));
    CHECK(!resolve(Kind::NAV, "room.nav.old", active));
    CHECK(!resolve(Kind::BSP, std::string(1024, 'x'), active));
    CHECK(resolve(Kind::BSP, "cstrike\\maps\\room.bsp", active));
#ifdef _WIN32
    CHECK(resolve(Kind::BSP, "cstrike/maps/ROOM.BSP", active));
#else
    CHECK(!resolve(Kind::BSP, "cstrike/maps/ROOM.BSP", active));
#endif
    fs::remove("czero/maps/room.nav");
    CHECK(!resolve(Kind::NAV, "", active, &map.GetSource()));
    CHECK(!resolve(Kind::NAV, "cstrike/maps/room.nav", active, &map.GetSource()));
    CHECK(resolve(Kind::NAV, "", {active.gameRoot, true}, &map.GetSource()));
    files.write("czero/maps/room.nav", nav(5, static_cast<uint32_t>(cz.size())));

    const auto time = fs::last_write_time("cstrike/maps/room.bsp");
    auto selected = resolve(Kind::BSP, "room", active);
    files.write("cstrike/maps/room.bsp", bsp("B"));
    fs::last_write_time("cstrike/maps/room.bsp", time);
    CHECK(map.Load(std::move(selected)));
    const auto first = map.GetSource().fingerprint;
    CHECK(map.Load(resolve(Kind::BSP, "room", active)));
    CHECK(first != map.GetSource().fingerprint);
    files.write("maps/renamed.bsp", cs);
    CHECK(map.Load("maps/renamed.bsp") && map.GetSource().fingerprint == first);
    CHECK(map.LoadFromMemory(cs.data(), cs.size(), "memory"));
    CHECK(map.GetSource().origin == Origin::Memory && map.GetMapName() == "memory");
    CHECK(map.GetSource().fingerprint == first && map.GetSource().path.empty());
    files.write("czero/maps/room.meta", {0, 1, 2});
    CHECK(mesh.Load("czero/maps/room.nav"));
    CHECK(!mesh.Load("maps/missing.nav") && mesh.IsLoaded());
    CHECK(!map.Load("maps/missing.bsp") && map.IsLoaded());
    map.Unload();
    mesh.Unload();
    CHECK(map.GetMapName().empty() && mesh.GetAreaCount() == 0);
    std::cout << "Checked source selection, revision identity and direct loader failure\n";
}

int main() try {
    checkRecords();
    checkSelection();
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
