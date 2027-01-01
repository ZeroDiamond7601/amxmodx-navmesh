#include "../bsp_file.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <type_traits>

namespace {
bool finiteVector(const Vector3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bool range(int first, int length, int total) {
    return first >= 0 && length >= 0 && first <= total && length <= total - first;
}

bool contents(int value) {
    return value >= -16 && value <= -1; // Includes GoldSrc CONTENTS_LADDER.
}

// Memoize subtree height so shared children are legal and the longest path
// stays within the trace recursion budget, even when visited in reverse order.
template<class Node>
bool validTree(const Node* nodes, int count, int planes, int leaves) {
    if (count > 65536) return false;
    std::vector<int> heights(count, 0);
    auto visit = [&](auto& self, int id, int depth) -> int {
        if (id < 0) return (leaves ? id >= -leaves : contents(id)) ? 0 : -1;
        if (id >= count || depth >= 128) return -1;
        int& height = heights[id];
        if (height != 0) return height;
        height = -1;
        const auto& node = nodes[id];
        if (node.planenum < 0 || node.planenum >= planes) return -1;
        const int a = self(self, node.children[0], depth + 1);
        if (a < 0) return -1;
        const int b = self(self, node.children[1], depth + 1);
        if (b < 0) return -1;
        height = 1 + std::max(a, b);
        return height;
    };
    for (int i = 0; i < count; ++i) {
        const int height = visit(visit, i, 0);
        if (height < 0 || height > 128) return false;
    }
    return true;
}
}

bool BSPFile::ParseLumps(const uint8_t* buffer, size_t size) {
    static_assert(sizeof(dheader_t) == 124 && sizeof(dmodel_t) == 64);
    if (size < sizeof(dheader_t)) return Reject("truncated BSP header");
    dheader_t header;
    std::memcpy(&header, buffer, sizeof(header));
    if (header.version != BSP_VERSION_GOLDSRC) return Reject("unsupported BSP version");
    for (int i = 0; i < BSP_HEADER_LUMPS; ++i) {
        const auto& part = header.lumps[i];
        if (!range(part.fileofs, part.filelen, static_cast<int>(size)))
            return Reject("BSP lump outside input");
        if (!part.filelen) continue;
        if (part.fileofs < static_cast<int>(sizeof(header))) return Reject("BSP lump overlaps header");
        for (int j = 0; j < i; ++j) {
            const auto& other = header.lumps[j];
            if (other.filelen && part.fileofs < other.fileofs + other.filelen &&
                other.fileofs < part.fileofs + part.filelen) return Reject("overlapping BSP lumps");
        }
    }
    auto view = [&](int id, const auto*& data, int& count, int alignment = 4) {
        const auto& part = header.lumps[id];
        if (part.filelen % sizeof(*data) || (part.filelen && part.fileofs % alignment)) return false;
        using Pointer = std::remove_reference_t<decltype(data)>;
        data = part.filelen ? reinterpret_cast<Pointer>(buffer + part.fileofs) : nullptr;
        count = static_cast<int>(part.filelen / sizeof(*data));
        return true;
    };
    if (!view(LUMP_PLANES, m_planes, m_numPlanes) ||
        !view(LUMP_NODES, m_nodes, m_numNodes) ||
        !view(LUMP_CLIPNODES, m_clipnodes, m_numClipnodes) ||
        !view(LUMP_LEAVES, m_leaves, m_numLeaves) ||
        !view(LUMP_MODELS, m_models, m_numModels) ||
        !view(LUMP_TEXINFO, m_texinfo, m_numTexInfo) ||
        !view(LUMP_FACES, m_faces, m_numFaces) ||
        !view(LUMP_VERTICES, m_vertices, m_numVertices) ||
        !view(LUMP_EDGES, m_edges, m_numEdges, 2) ||
        !view(LUMP_SURFEDGES, m_surfedges, m_numSurfEdges) ||
        !view(LUMP_MARKSURFACES, m_marksurfaces, m_numMarkSurfaces, 2))
        return Reject("partial or misaligned BSP records");
    view(LUMP_LIGHTING, m_lightdata, m_lightdatalen, 1);
    view(LUMP_VISIBILITY, m_visdata, m_visdatalen, 1);
    const auto& textures = header.lumps[LUMP_TEXTURES];
    if (textures.filelen && !ParseTextures(buffer + textures.fileofs, textures.filelen))
        return Reject("invalid BSP texture directory or mip range");
    if (!ValidateReferences()) return false;
    const auto& entities = header.lumps[LUMP_ENTITIES];
    if (entities.filelen) {
        if (entities.filelen > 4 * 1024 * 1024 ||
            !BSPEntityParser::Parse(reinterpret_cast<const char*>(buffer + entities.fileofs),
                entities.filelen, m_entities)) return Reject("invalid BSP entity block");
        for (const auto& ent : m_entities) {
            const auto model = ent.GetString("model");
            if (model.empty() || model.front() != '*') continue;
            int index = 0;
            const auto end = model.data() + model.size();
            const auto parsed = std::from_chars(model.data() + 1, end, index);
            if (parsed.ec != std::errc() || parsed.ptr != end || index <= 0 || index >= m_numModels)
                return Reject("invalid BSP brush model");
        }
    }
    return true;
}

bool BSPFile::ParseTextures(const uint8_t* data, size_t length) {
    if (length < 4) return false;
    int32_t count;
    std::memcpy(&count, data, 4);
    if (count < 0 || count > 65535 || static_cast<size_t>(count) > (length - 4) / 4) return false;
    const int directory = 4 + count * 4;
    m_textures.resize(count);
    for (int i = 0; i < count; ++i) {
        int32_t offset;
        std::memcpy(&offset, data + 4 + i * 4, 4);
        if (offset == -1) continue;
        if (offset < directory || !range(offset, sizeof(miptex_t), static_cast<int>(length))) return false;
        miptex_t tex;
        std::memcpy(&tex, data + offset, sizeof(tex));
        if (!tex.width || !tex.height || tex.width > 16384 || tex.height > 16384) return false;
        const size_t available = length - offset;
        size_t previousEnd = sizeof(tex);
        for (int level = 0; level < 4; ++level) {
            const size_t start = tex.offsets[level];
            if (!tex.offsets[0]) {
                if (start) return false;
                continue; // external WAD
            }
            const size_t pixels = (tex.width >> level) * (tex.height >> level);
            if (!pixels || start < previousEnd || start > available || pixels > available - start)
                return false;
            previousEnd = start + pixels;
        }
        auto& info = m_textures[i];
        std::memcpy(info.name, tex.name, std::min(sizeof(info.name) - 1, sizeof(tex.name)));
        info.width = tex.width;
        info.height = tex.height;
    }
    m_texlumpData = data;
    m_texlumpLen = static_cast<int>(length);
    return true;
}

bool BSPFile::ValidateReferences() {
    if (!m_numModels || !m_numNodes || !m_numLeaves) return Reject("missing BSP world");
    for (int i = 0; i < m_numPlanes; ++i) {
        const auto& p = m_planes[i];
        if (!finiteVector(p.normal) || !std::isfinite(p.dist) || p.type < 0 || p.type > PLANE_ANYZ)
            return Reject("invalid BSP plane");
    }
    if (!validTree(m_nodes, m_numNodes, m_numPlanes, m_numLeaves) ||
        !validTree(m_clipnodes, m_numClipnodes, m_numPlanes, 0))
        return Reject("invalid or cyclic BSP tree");
    for (int i = 0; i < m_numModels; ++i) {
        const auto& m = m_models[i];
        if (!finiteVector(m.mins) || !finiteVector(m.maxs) || !finiteVector(m.origin) ||
            m.mins.x > m.maxs.x || m.mins.y > m.maxs.y || m.mins.z > m.maxs.z ||
            !range(m.firstface, m.numfaces, m_numFaces) ||
            m.visleafs < 0 || m.visleafs >= m_numLeaves ||
            m.headnode[0] < 0 || m.headnode[0] >= m_numNodes)
            return Reject("invalid BSP model");
        for (int h = 1; h < 4; ++h) {
            const int id = m.headnode[h];
            if (id < 0 ? !contents(id) : id >= m_numClipnodes) return Reject("invalid BSP hull root");
        }
    }
    for (int i = 0; i < m_numNodes; ++i)
        if (!range(m_nodes[i].firstface, m_nodes[i].numfaces, m_numFaces))
            return Reject("invalid BSP node face range");
    for (int i = 0; i < m_numLeaves; ++i) {
        const auto& leaf = m_leaves[i];
        if (!contents(leaf.contents) || !range(leaf.firstmarksurface, leaf.nummarksurfaces, m_numMarkSurfaces))
            return Reject("invalid BSP leaf");
        if (leaf.visofs < -1 || leaf.visofs >= m_visdatalen) return Reject("invalid BSP visibility offset");
    }
    for (int i = 0; i < m_numMarkSurfaces; ++i)
        if (m_marksurfaces[i] >= m_numFaces) return Reject("invalid BSP marksurface");
    for (int i = 0; i < m_numVertices; ++i)
        if (!finiteVector(m_vertices[i].point)) return Reject("invalid BSP vertex");
    for (int i = 0; i < m_numEdges; ++i)
        if (m_edges[i].v[0] >= m_numVertices || m_edges[i].v[1] >= m_numVertices)
            return Reject("invalid BSP edge");
    for (int i = 0; i < m_numSurfEdges; ++i) {
        const int id = m_surfedges[i];
        if (id <= -m_numEdges || id >= m_numEdges) return Reject("invalid BSP surfedge");
    }
    for (int i = 0; i < m_numTexInfo; ++i) {
        const auto& t = m_texinfo[i];
        if (t.miptex < 0 || static_cast<size_t>(t.miptex) >= m_textures.size())
            return Reject("invalid BSP texture reference");
        for (const auto& axis : t.vecs)
            for (float value : axis) if (!std::isfinite(value)) return Reject("invalid BSP texture axis");
    }
    for (int i = 0; i < m_numFaces; ++i) {
        const auto& f = m_faces[i];
        if (f.planenum < 0 || f.planenum >= m_numPlanes || f.side < 0 || f.side > 1 ||
            f.texinfo < 0 || f.texinfo >= m_numTexInfo || f.numedges < 3 ||
            !range(f.firstedge, f.numedges, m_numSurfEdges)) return Reject("invalid BSP face");
        if (f.lightofs != -1 && !range(f.lightofs, 3, m_lightdatalen))
            return Reject("invalid BSP light offset");
    }
    return true;
}
