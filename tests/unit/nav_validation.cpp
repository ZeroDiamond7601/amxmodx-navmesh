#include "../fixtures/map_fixture.h"
#include "nav/nav_file.h"
using namespace fixture;

static void put(Bytes& b, size_t at, uint32_t value) {
    for (int i = 0; i < 4; ++i) b.at(at + i) = static_cast<uint8_t>(value >> (8 * i));
}

int main(int argc, char** argv) try {
    NavMesh mesh;
    for (int i = 1; i < argc; ++i) {
        if (!mesh.Load(argv[i])) {
            std::cerr << argv[i] << " " << mesh.LastError() << " area=" << mesh.ErrorArea()
                      << " offset=" << mesh.ErrorOffset() << '\n';
            return 1;
        }
        std::cout << mesh.GetSource().name << " v" << mesh.GetVersion() << " areas="
                  << mesh.GetAreaCount() << " size=" << mesh.GetBspSize() << '\n';
    }
    if (argc > 1) return 0;
    Sandbox files;
    for (unsigned version : {4u, 5u}) {
        auto valid = nav(version, 448, true);
        CHECK(mesh.LoadFromMemory(valid.data(), valid.size()));
        auto* old = mesh.GetAreaByID(7);
        auto reject = [&](const Bytes& data) {
            CHECK(!mesh.LoadFromMemory(data.data(), data.size()));
            const std::string field = mesh.LastError();
            CHECK(!field.empty() && mesh.GetAreaByID(7) == old);
            files.write("maps/test.nav", data);
            CHECK(!mesh.Load("maps/test.nav") && field == mesh.LastError());
            CHECK(mesh.GetAreaByID(7) == old && mesh.IsLoaded());
        };
        size_t a = version == 4 ? 16 : 25;
        for (size_t end = 1; end < valid.size(); ++end)
            CHECK(!mesh.LoadFromMemory(valid.data(), end) && mesh.GetAreaByID(7) == old);
        auto bad = [&](size_t offset, uint32_t value) {
            auto data = valid;
            put(data, offset, value);
            reject(data);
        };
        bad(0, 1); bad(4, 6); bad(a-4, UINT32_MAX); bad(a, 0);
        bad(a + (version == 4 ? 110 : 112), 7);
        bad(a+5, 0x7fc00000); bad(a+17, 0); bad(a+29, 0x7f800000);
        bad(a+37, UINT32_MAX); bad(a+45, 9999); bad(a+58, 0);
        bad(a+76, 888); bad(a+90, UINT32_MAX); bad(a+94, 777); bad(a+105, 1234);
        for (size_t field : {84, 89, 98, 103}) {
            auto bytes = valid;
            bytes[a + field] = 255;
            reject(bytes);
        }
        if (version == 5) {
            bad(14, 65535);
            auto bytes = valid;
            bytes[a + 110] = 2;
            reject(bytes);
        }
        valid.push_back(0);
        CHECK(mesh.LoadFromMemory(valid.data(), valid.size()) && mesh.TrailingBytes() == 1);
        valid.resize(valid.size() + 1024 * 1024);
        CHECK(!mesh.LoadFromMemory(valid.data(), valid.size()));
        auto oneWay = nav(version, 448);
        put(oneWay, a + 41, 0);
        oneWay.erase(oneWay.begin() + a + 45, oneWay.begin() + a + 49);
        CHECK(mesh.LoadFromMemory(oneWay.data(), oneWay.size()));
        CHECK(mesh.GetAreaByID(7)->GetAdjacentList(NAV_DIR_EAST).empty());
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
