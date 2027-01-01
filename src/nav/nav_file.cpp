#include "nav_file.h"
#include "../bsp/bsp_file.h"
#include <fstream>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <memory>
#include <unordered_set>

NavMesh::NavMesh()
    : m_loaded(false), m_version(0), m_bspSize(0) {
}

NavMesh::~NavMesh() {
    Unload();
}

void NavMesh::ClearLadders() {
    for (NavLadder* ladder : m_ladders) {
        delete ladder;
    }
    m_ladders.clear();
}

void NavMesh::Unload() {
    m_loaded = false;
    m_source = {};
    m_resident = 0;
    m_trailing = 0;
    m_version = 0;
    m_bspSize = 0;

    for (NavArea* area : m_areas) {
        delete area;
    }
    m_areas.clear();
    m_placeNames.clear();
    m_grid.Reset();
    ClearLadders();
}

NavArea* NavMesh::GetArea(size_t index) const {
    if (index >= m_areas.size()) return nullptr;
    return m_areas[index];
}

std::string NavMesh::GetPlaceName(uint16_t placeId) const {
    if (placeId == 0 || placeId > m_placeNames.size()) {
        return "";
    }
    return m_placeNames[placeId - 1];
}

bool NavMesh::Load(const std::string& filepath) {
    return Load(mapio::openFile(filepath));
}

void NavMesh::Swap(NavMesh& other) noexcept {
    using std::swap;
    swap(m_resident, other.m_resident);
    swap(m_trailing, other.m_trailing);
    swap(m_loaded, other.m_loaded);
    swap(m_source, other.m_source);
    swap(m_version, other.m_version);
    swap(m_bspSize, other.m_bspSize);
    swap(m_grid, other.m_grid);
    swap(m_areas, other.m_areas);
    swap(m_placeNames, other.m_placeNames);
    swap(m_ladders, other.m_ladders);
}

bool NavMesh::LoadFromMemory(const uint8_t* data, size_t size, const std::string& name) {
    mapio::Source source;
    source.origin = mapio::Origin::Memory;
    source.name = name;
    return Parse(data, size, std::move(source));
}

bool NavMesh::Load(mapio::Input&& input) {
    return Parse(input ? input.data.data() : nullptr, input.data.size(), std::move(input.source));
}

bool NavMesh::Parse(const uint8_t* buffer, size_t size, mapio::Source source) try {
    NavMesh candidate;
    m_area = 0;
    m_offset = 0;
    m_error = "NAV header";
    if (!buffer || size < 16 || size > 64u * 1024 * 1024) return false;
    size_t& cursor = m_offset;
    size_t budget = 96u * 1024 * 1024;
    auto admit = [&](size_t count, size_t wire, size_t cost) {
        if (count > (size - cursor) / wire || count > budget / cost) return false;
        budget -= count * cost;
        return true;
    };
    auto coordinate = [](float n) { return std::isfinite(n) && std::abs(n) <= 131072.0f; };
    auto point = [&](const Vector3& v) { return coordinate(v.x) && coordinate(v.y) && coordinate(v.z); };
    std::unordered_map<uint32_t, NavArea*> ids;
    std::unordered_set<uint32_t> spots;
    auto& areas = candidate.m_areas;
    auto& places = candidate.m_placeNames;
    auto& version = candidate.m_version;

    #define READ_RAW(dest, bytes) \
        do { \
            if ((bytes) > size - cursor) return false; \
            std::memcpy(&(dest), buffer + cursor, (bytes)); \
            cursor += (bytes); \
        } while (0)

    #define READ_TYPE(var, type) READ_RAW(var, sizeof(type))

    uint32_t magic = 0;
    READ_TYPE(magic, uint32_t);
    if (magic != NAV_MAGIC_NUMBER) return false;

    READ_TYPE(version, uint32_t);
    if (version < NAV_VERSION_4 || version > NAV_VERSION_CURRENT) {
        m_error = "NAV version";
        return false;
    }

    // Read BSP size (v4+)
    READ_TYPE(candidate.m_bspSize, uint32_t);

    // Read Place Directory (v5+)
    if (version >= NAV_VERSION_5) {
        uint16_t placeCount = 0;
        READ_TYPE(placeCount, uint16_t);
        m_error = "place directory";
        if (!admit(placeCount, 3, sizeof(std::string))) return false;
        places.reserve(placeCount);

        for (uint16_t i = 0; i < placeCount; i++) {
            uint16_t strLen = 0;
            READ_TYPE(strLen, uint16_t);
            if (!strLen || strLen > 1024 || !admit(strLen, 1, 1)) return false;

            std::string name(reinterpret_cast<const char*>(buffer + cursor), strLen);
            cursor += strLen;

            // Trim null terminators if present
            while (!name.empty() && name.back() == '\0') {
                name.pop_back();
            }
            if (name.empty() || name.find('\0') != std::string::npos) return false;
            places.push_back(std::move(name));
        }
    }

    // Read Area count
    m_error = "area count";
    uint32_t areaCount = 0;
    READ_TYPE(areaCount, uint32_t);
    if (areaCount == 0 || areaCount > 65536 || !admit(areaCount, version == 4 ? 59 : 61, sizeof(NavArea) + 160)) {
        return false;
    }

    size_t gridRefs = 0;
    areas.reserve(areaCount);

    float minX = 999999.0f, minY = 999999.0f;
    float maxX = -999999.0f, maxY = -999999.0f;

    for (uint32_t i = 0; i < areaCount; i++) {
        NavArea* area = new NavArea();
        areas.push_back(area);

        uint32_t id = 0;
        READ_TYPE(id, uint32_t);
        m_error = "area ID";
        m_area = id;
        if (!id || id == UINT32_MAX || !ids.emplace(id, area).second) return false;
        area->SetID(id);
        m_error = "area bounds";

        uint8_t flags = 0;
        READ_TYPE(flags, uint8_t);
        area->SetAttributes(flags);

        NavExtent extent;
        READ_RAW(extent.lo, 3 * sizeof(float));
        READ_RAW(extent.hi, 3 * sizeof(float));
        if (!point(extent.lo) || !point(extent.hi) || extent.hi.x <= extent.lo.x ||
            extent.hi.y <= extent.lo.y) return false;
        gridRefs += (2 + static_cast<size_t>((extent.hi.x - extent.lo.x) / 300)) *
                    (2 + static_cast<size_t>((extent.hi.y - extent.lo.y) / 300));
        if (gridRefs > 2000000) return false;
        area->SetExtent(extent);

        float neZ = 0.0f, swZ = 0.0f;
        READ_TYPE(neZ, float);
        READ_TYPE(swZ, float);
        if (!coordinate(neZ) || !coordinate(swZ)) return false;
        area->SetCornerHeights(neZ, swZ);

        minX = std::min(minX, extent.lo.x);
        minY = std::min(minY, extent.lo.y);
        maxX = std::max(maxX, extent.hi.x);
        maxY = std::max(maxY, extent.hi.y);

        // 4 directions
        for (int d = 0; d < NUM_NAV_DIRECTIONS; d++) {
            uint32_t connCount = 0;
            m_error = "adjacency";
            READ_TYPE(connCount, uint32_t);
            if (!admit(connCount, 4, sizeof(NavConnect))) return false;
            auto& list = area->GetAdjacentList(static_cast<NavDirType>(d));
            list.reserve(connCount);

            for (uint32_t c = 0; c < connCount; c++) {
                uint32_t targetId = 0;
                READ_TYPE(targetId, uint32_t);
                list.push_back(NavConnect(targetId, nullptr));
            }
        }

        // Hiding spots
        uint8_t hidingCount = 0;
        m_error = "hiding spot";
        READ_TYPE(hidingCount, uint8_t);
        if (!admit(hidingCount, 17, sizeof(NavHidingSpot) + 48)) return false;
        area->GetHidingSpots().reserve(hidingCount);

        for (uint8_t h = 0; h < hidingCount; h++) {
            uint32_t hid = 0;
            Vector3 hpos;
            uint8_t hflags = 0;
            READ_TYPE(hid, uint32_t);
            READ_RAW(hpos, 3 * sizeof(float));
            READ_TYPE(hflags, uint8_t);
            if (!point(hpos) || !spots.insert(hid).second) return false;
            area->GetHidingSpots().push_back(NavHidingSpot(hid, hpos, hflags));
        }

        // Approach areas
        uint8_t approachCount = 0;
        m_error = "approach";
        READ_TYPE(approachCount, uint8_t);
        if (!admit(approachCount, 14, sizeof(NavApproachInfo))) return false;
        area->GetApproachInfo().reserve(approachCount);

        for (uint8_t a = 0; a < approachCount; a++) {
            NavApproachInfo info;
            READ_TYPE(info.hereId, uint32_t);
            READ_TYPE(info.prevId, uint32_t);
            uint8_t pHow = 0;
            READ_TYPE(pHow, uint8_t);
            if (pHow > NUM_NAV_TRAVERSE_TYPES || (info.prevId && pHow == NUM_NAV_TRAVERSE_TYPES)) return false;
            info.prevHow = static_cast<NavTraverseType>(pHow);
            READ_TYPE(info.nextId, uint32_t);
            uint8_t nHow = 0;
            READ_TYPE(nHow, uint8_t);
            if (nHow > NUM_NAV_TRAVERSE_TYPES || (info.nextId && nHow == NUM_NAV_TRAVERSE_TYPES)) return false;
            info.nextHow = static_cast<NavTraverseType>(nHow);
            area->GetApproachInfo().push_back(info);
        }

        // Encounter paths
        uint32_t encounterCount = 0;
        m_error = "encounter";
        READ_TYPE(encounterCount, uint32_t);
        if (!admit(encounterCount, 11, sizeof(NavSpotEncounter))) return false;
        area->GetSpotEncounters().reserve(encounterCount);

        for (uint32_t e = 0; e < encounterCount; e++) {
            NavSpotEncounter enc;
            READ_TYPE(enc.fromId, uint32_t);
            uint8_t fDir = 0;
            READ_TYPE(fDir, uint8_t);
            if (fDir >= NUM_NAV_DIRECTIONS) return false;
            enc.fromDir = static_cast<NavDirType>(fDir);

            READ_TYPE(enc.toId, uint32_t);
            uint8_t tDir = 0;
            READ_TYPE(tDir, uint8_t);
            if (tDir >= NUM_NAV_DIRECTIONS) return false;
            enc.toDir = static_cast<NavDirType>(tDir);

            uint8_t spotCount = 0;
            m_error = "encounter spot";
            READ_TYPE(spotCount, uint8_t);
            if (!admit(spotCount, 5, sizeof(NavSpotOrder))) return false;
            enc.spotList.reserve(spotCount);

            for (uint8_t s = 0; s < spotCount; s++) {
                NavSpotOrder order;
                READ_TYPE(order.id, uint32_t);
                uint8_t st = 0;
                READ_TYPE(st, uint8_t);
                order.t = static_cast<float>(st) / 255.0f;
                enc.spotList.push_back(order);
            }

            area->GetSpotEncounters().push_back(std::move(enc));
        }

        // Place ID (v5+)
        if (version >= NAV_VERSION_5) {
            uint16_t placeId = 0;
            READ_TYPE(placeId, uint16_t);
            m_error = "place ID";
            if (placeId > places.size()) return false;
            if (placeId && places[placeId-1].size() > budget) return false;
            if (placeId) budget -= places[placeId-1].size();
            area->SetPlace(placeId);
            area->SetPlaceName(candidate.GetPlaceName(placeId));
        }
    }

    #undef READ_RAW
    #undef READ_TYPE

    m_error = "trailing NAV data";
    if (size - cursor > 1024 * 1024) return false;
    candidate.m_trailing = size - cursor;
    if (!candidate.PostLoad(ids)) {
        m_error = candidate.m_error;
        m_area = candidate.m_area;
        return false;
    }
    for (auto* area : areas) {
        m_area = area->GetID();
        m_error = "encounter hiding reference";
        for (const auto& enc : area->GetSpotEncounters())
            for (const auto& spot : enc.spotList) if (!spots.count(spot.id)) return false;
    }
    m_error = "grid";
    const size_t cells = (1 + static_cast<size_t>(std::ceil((maxX-minX)/300))) *
                         (1 + static_cast<size_t>(std::ceil((maxY-minY)/300)));
    if (cells > 262144 || cells * sizeof(std::vector<NavArea*>) + gridRefs * 16 > budget) return false;
    candidate.m_resident = 96u * 1024 * 1024 - budget +
        cells * sizeof(std::vector<NavArea*>) + gridRefs * 16;
    candidate.m_grid.Initialize(minX, maxX, minY, maxY, 300.0f);
    for (auto* area : areas) candidate.m_grid.AddArea(area);
    for (auto* area : areas) if (candidate.GetAreaByID(area->GetID()) != area) return false;
    candidate.m_source = std::move(source);
    candidate.m_source.identify(buffer, size, version);
    candidate.m_loaded = true;
    Swap(candidate);
    m_error = "";
    m_area = 0;
    return true;
} catch (const std::bad_alloc&) {
    m_error = "NAV memory";
    return false;
}

bool NavMesh::PostLoad(const std::unordered_map<uint32_t, NavArea*>& ids) {
    auto lookup = [&](uint32_t id) {
        auto it = ids.find(id);
        return it == ids.end() ? nullptr : it->second;
    };
    for (auto* area : m_areas) {
        m_area = area->GetID();
        m_error = "adjacency target";
        for (int d = 0; d < NUM_NAV_DIRECTIONS; ++d) {
            for (auto& conn : area->GetAdjacentList(static_cast<NavDirType>(d))) {
                conn.area = lookup(conn.id);
                if (!conn.area) return false;
            }
        }
        m_error = "approach reference";
        for (auto& app : area->GetApproachInfo()) {
            app.here = lookup(app.hereId);
            app.prev = lookup(app.prevId);
            app.next = lookup(app.nextId);
            if (!app.here || (app.prevId && !app.prev) || (app.nextId && !app.next)) return false;
        }
        m_error = "encounter endpoint";
        for (auto& enc : area->GetSpotEncounters()) {
            enc.from = lookup(enc.fromId);
            enc.to = lookup(enc.toId);
            if (!enc.from || !enc.to) return false;
        }
    }
    return true;
}

bool NavMesh::Save(const std::string& filepath) const {
    if (!m_loaded) return false;

    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) return false;

    uint32_t magic = NAV_MAGIC_NUMBER;
    file.write(reinterpret_cast<const char*>(&magic), sizeof(uint32_t));

    uint32_t version = NAV_VERSION_5;
    file.write(reinterpret_cast<const char*>(&version), sizeof(uint32_t));

    file.write(reinterpret_cast<const char*>(&m_bspSize), sizeof(uint32_t));

    // Place directory
    uint16_t placeCount = static_cast<uint16_t>(m_placeNames.size());
    file.write(reinterpret_cast<const char*>(&placeCount), sizeof(uint16_t));

    for (const auto& name : m_placeNames) {
        uint16_t len = static_cast<uint16_t>(name.size() + 1);
        file.write(reinterpret_cast<const char*>(&len), sizeof(uint16_t));
        file.write(name.c_str(), len);
    }

    // Area count
    uint32_t areaCount = static_cast<uint32_t>(m_areas.size());
    file.write(reinterpret_cast<const char*>(&areaCount), sizeof(uint32_t));

    for (const NavArea* area : m_areas) {
        uint32_t id = area->GetID();
        file.write(reinterpret_cast<const char*>(&id), sizeof(uint32_t));

        uint8_t flags = area->GetAttributes();
        file.write(reinterpret_cast<const char*>(&flags), sizeof(uint8_t));

        const NavExtent& ext = area->GetExtent();
        file.write(reinterpret_cast<const char*>(&ext.lo), 3 * sizeof(float));
        file.write(reinterpret_cast<const char*>(&ext.hi), 3 * sizeof(float));

        float neZ = area->GetNEZ();
        float swZ = area->GetSWZ();
        file.write(reinterpret_cast<const char*>(&neZ), sizeof(float));
        file.write(reinterpret_cast<const char*>(&swZ), sizeof(float));

        for (int d = 0; d < NUM_NAV_DIRECTIONS; d++) {
            const auto& list = area->GetAdjacentList(static_cast<NavDirType>(d));
            uint32_t count = static_cast<uint32_t>(list.size());
            file.write(reinterpret_cast<const char*>(&count), sizeof(uint32_t));

            for (const auto& conn : list) {
                uint32_t cid = conn.area ? conn.area->GetID() : conn.id;
                file.write(reinterpret_cast<const char*>(&cid), sizeof(uint32_t));
            }
        }

        const auto& hiding = area->GetHidingSpots();
        uint8_t hCount = static_cast<uint8_t>(std::min(size_t(255), hiding.size()));
        file.write(reinterpret_cast<const char*>(&hCount), sizeof(uint8_t));

        for (uint8_t h = 0; h < hCount; h++) {
            file.write(reinterpret_cast<const char*>(&hiding[h].id), sizeof(uint32_t));
            file.write(reinterpret_cast<const char*>(&hiding[h].pos), 3 * sizeof(float));
            file.write(reinterpret_cast<const char*>(&hiding[h].flags), sizeof(uint8_t));
        }

        const auto& approach = area->GetApproachInfo();
        uint8_t aCount = static_cast<uint8_t>(std::min(size_t(255), approach.size()));
        file.write(reinterpret_cast<const char*>(&aCount), sizeof(uint8_t));

        for (uint8_t a = 0; a < aCount; a++) {
            uint32_t hId = approach[a].here ? approach[a].here->GetID() : approach[a].hereId;
            uint32_t pId = approach[a].prev ? approach[a].prev->GetID() : approach[a].prevId;
            uint8_t pHow = static_cast<uint8_t>(approach[a].prevHow);
            uint32_t nId = approach[a].next ? approach[a].next->GetID() : approach[a].nextId;
            uint8_t nHow = static_cast<uint8_t>(approach[a].nextHow);

            file.write(reinterpret_cast<const char*>(&hId), sizeof(uint32_t));
            file.write(reinterpret_cast<const char*>(&pId), sizeof(uint32_t));
            file.write(reinterpret_cast<const char*>(&pHow), sizeof(uint8_t));
            file.write(reinterpret_cast<const char*>(&nId), sizeof(uint32_t));
            file.write(reinterpret_cast<const char*>(&nHow), sizeof(uint8_t));
        }

        const auto& encounters = area->GetSpotEncounters();
        uint32_t eCount = static_cast<uint32_t>(encounters.size());
        file.write(reinterpret_cast<const char*>(&eCount), sizeof(uint32_t));

        for (const auto& enc : encounters) {
            uint32_t fId = enc.from ? enc.from->GetID() : enc.fromId;
            uint8_t fDir = static_cast<uint8_t>(enc.fromDir);
            uint32_t tId = enc.to ? enc.to->GetID() : enc.toId;
            uint8_t tDir = static_cast<uint8_t>(enc.toDir);

            file.write(reinterpret_cast<const char*>(&fId), sizeof(uint32_t));
            file.write(reinterpret_cast<const char*>(&fDir), sizeof(uint8_t));
            file.write(reinterpret_cast<const char*>(&tId), sizeof(uint32_t));
            file.write(reinterpret_cast<const char*>(&tDir), sizeof(uint8_t));

            uint8_t sCount = static_cast<uint8_t>(std::min(size_t(255), enc.spotList.size()));
            file.write(reinterpret_cast<const char*>(&sCount), sizeof(uint8_t));

            for (uint8_t s = 0; s < sCount; s++) {
                uint32_t sId = enc.spotList[s].id;
                uint8_t st = static_cast<uint8_t>(enc.spotList[s].t * 255.0f);
                file.write(reinterpret_cast<const char*>(&sId), sizeof(uint32_t));
                file.write(reinterpret_cast<const char*>(&st), sizeof(uint8_t));
            }
        }

        uint16_t pId = area->GetPlace();
        file.write(reinterpret_cast<const char*>(&pId), sizeof(uint16_t));
    }

    return true;
}

void NavMesh::BuildLadders(const BSPFile* bsp) {
    PrepareLadders(bsp, *this);
}

void NavMesh::PrepareLadders(const BSPFile* bsp, const NavMesh& graph) {
    ClearLadders();
    if (!bsp || !bsp->IsLoaded() || !graph.IsLoaded()) return;

    // Find all func_ladder entities in map
    auto ladderEntities = bsp->FindEntities("func_ladder");
    uint32_t nextLadderId = 1;

    for (const BSPEntity* ent : ladderEntities) {
        std::string modelStr = ent->GetString("model");
        if (modelStr.empty() || modelStr[0] != '*') continue;

        int modelIdx = std::atoi(modelStr.c_str() + 1);
        const dmodel_t* mod = bsp->GetModel(modelIdx);
        if (!mod) continue;

        auto ladder = std::make_unique<NavLadder>();
        ladder->id = nextLadderId++;
        ladder->top = Vector3((mod->mins.x + mod->maxs.x) * 0.5f,
                              (mod->mins.y + mod->maxs.y) * 0.5f,
                              mod->maxs.z);
        ladder->bottom = Vector3((mod->mins.x + mod->maxs.x) * 0.5f,
                                 (mod->mins.y + mod->maxs.y) * 0.5f,
                                 mod->mins.z);
        ladder->length = mod->maxs.z - mod->mins.z;
        ladder->width = std::max(mod->maxs.x - mod->mins.x, mod->maxs.y - mod->mins.y);
        ladder->dir = (mod->maxs.x - mod->mins.x >= mod->maxs.y - mod->mins.y) ? NAV_DIR_NORTH : NAV_DIR_EAST;

        // Find closest areas near top and bottom
        ladder->topForwardArea = graph.m_grid.GetNearestArea(ladder->top, 200.0f);
        ladder->bottomArea = graph.m_grid.GetNearestArea(ladder->bottom, 200.0f);

        m_ladders.push_back(ladder.get());
        ladder.release();
    }
}

NavArea* NavMesh::CreateArea(const NavExtent& extent, float neZ, float swZ) {
    uint32_t newId = 1;
    for (const NavArea* a : m_areas) {
        if (a && a->GetID() >= newId) {
            newId = a->GetID() + 1;
        }
    }
    NavArea* area = new NavArea(newId);
    area->SetExtent(extent);
    area->SetCornerHeights(neZ, swZ);
    m_areas.push_back(area);
    m_grid.AddArea(area);
    return area;
}

bool NavMesh::RemoveArea(uint32_t areaId) {
    auto it = std::find_if(m_areas.begin(), m_areas.end(), [areaId](NavArea* a) {
        return a && a->GetID() == areaId;
    });
    if (it == m_areas.end()) return false;
    NavArea* area = *it;

    for (NavArea* other : m_areas) {
        if (other && other != area) {
            other->Disconnect(area);
        }
    }

    m_grid.RemoveArea(area);
    m_areas.erase(it);
    delete area;
    return true;
}

NavArea* NavMesh::DuplicateArea(uint32_t sourceId, const Vector3& offset) {
    NavArea* src = GetAreaByID(sourceId);
    if (!src) return nullptr;

    NavExtent ext = src->GetExtent();
    ext.lo += offset;
    ext.hi += offset;
    float neZ = src->GetNEZ() + offset.z;
    float swZ = src->GetSWZ() + offset.z;

    NavArea* copy = CreateArea(ext, neZ, swZ);
    copy->SetAttributes(src->GetAttributes());
    copy->SetPlace(src->GetPlace());
    copy->SetPlaceName(src->GetPlaceName());
    return copy;
}

bool NavMesh::ConnectAreas(uint32_t fromId, uint32_t toId, bool bidirectional, int explicitDir) {
    NavArea* from = GetAreaByID(fromId);
    NavArea* to = GetAreaByID(toId);
    if (!from || !to || from == to) return false;

    NavDirType dirFrom;
    if (explicitDir >= 0 && explicitDir < NUM_NAV_DIRECTIONS) {
        dirFrom = static_cast<NavDirType>(explicitDir);
    } else {
        Vector3 delta = to->GetCenter() - from->GetCenter();
        if (std::abs(delta.x) > std::abs(delta.y)) {
            dirFrom = (delta.x > 0) ? NAV_DIR_EAST : NAV_DIR_WEST;
        } else {
            dirFrom = (delta.y > 0) ? NAV_DIR_SOUTH : NAV_DIR_NORTH;
        }
    }

    from->ConnectTo(to, dirFrom);

    if (bidirectional) {
        NavDirType dirTo = static_cast<NavDirType>((dirFrom + 2) % 4);
        to->ConnectTo(from, dirTo);
    }
    return true;
}

bool NavMesh::DisconnectAreas(uint32_t fromId, uint32_t toId, bool bidirectional) {
    NavArea* from = GetAreaByID(fromId);
    NavArea* to = GetAreaByID(toId);
    if (!from || !to) return false;

    from->Disconnect(to);
    if (bidirectional) {
        to->Disconnect(from);
    }
    return true;
}

void NavMesh::RebuildGrid(float cellSize) {
    m_grid.Reset();
    if (m_areas.empty()) {
        m_grid.Initialize(0.0f, 0.0f, 0.0f, 0.0f, cellSize);
        return;
    }

    float minX = 999999.0f, minY = 999999.0f;
    float maxX = -999999.0f, maxY = -999999.0f;

    for (NavArea* area : m_areas) {
        if (!area) continue;
        const auto& ext = area->GetExtent();
        minX = std::min(minX, ext.lo.x);
        minY = std::min(minY, ext.lo.y);
        maxX = std::max(maxX, ext.hi.x);
        maxY = std::max(maxY, ext.hi.y);
    }

    m_grid.Initialize(minX, maxX, minY, maxY, cellSize);
    for (NavArea* area : m_areas) {
        if (area) {
            m_grid.AddArea(area);
        }
    }
}

