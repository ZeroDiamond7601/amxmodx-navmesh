#include "bsp_entity.h"
#include <cstdio>
#include <cstdlib>
#include <cctype>

bool BSPEntity::HasKey(const std::string& key) const {
    return keyvalues.find(key) != keyvalues.end();
}

std::string BSPEntity::GetString(const std::string& key, const std::string& defaultVal) const {
    auto it = keyvalues.find(key);
    if (it != keyvalues.end()) {
        return it->second;
    }
    return defaultVal;
}

bool BSPEntity::GetVector(const std::string& key, Vector3& outVec) const {
    auto it = keyvalues.find(key);
    if (it == keyvalues.end()) return false;

    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    if (std::sscanf(it->second.c_str(), "%f %f %f", &vx, &vy, &vz) == 3) {
        outVec.x = vx;
        outVec.y = vy;
        outVec.z = vz;
        return true;
    }
    return false;
}

float BSPEntity::GetFloat(const std::string& key, float defaultVal) const {
    auto it = keyvalues.find(key);
    if (it != keyvalues.end()) {
        return static_cast<float>(std::atof(it->second.c_str()));
    }
    return defaultVal;
}

int BSPEntity::GetInt(const std::string& key, int defaultVal) const {
    auto it = keyvalues.find(key);
    if (it != keyvalues.end()) {
        return std::atoi(it->second.c_str());
    }
    return defaultVal;
}

bool BSPEntity::GetOrigin(Vector3& outOrigin) const {
    return GetVector("origin", outOrigin);
}

bool BSPEntityParser::Parse(const char* data, size_t length, std::vector<BSPEntity>& outEntities) {
    outEntities.clear();
    if (!data || length == 0) return false;

    while (length && data[length - 1] == '\0') --length;
    for (size_t j = 0; j < length; ++j) if (!data[j]) return false;
    size_t i = 0;
    auto skip = [&]() {
        while (i < length) {
            if (std::isspace(static_cast<unsigned char>(data[i]))) ++i;
            else if (i + 1 < length && data[i] == '/' && data[i + 1] == '/') {
                while (i < length && data[i] != '\n') ++i;
            } else break;
        }
    };
    auto quoted = [&](std::string& value) {
        skip();
        if (i == length || data[i++] != '"') return false;
        const size_t first = i;
        while (i < length && data[i] != '"') ++i;
        if (i == length) return false;
        value.assign(data + first, i - first);
        ++i;
        return true;
    };
    std::vector<BSPEntity> parsed;
    skip();
    while (i < length) {
        if (data[i++] != '{' || parsed.size() >= 65536) return false;
        BSPEntity entity;
        skip();
        while (i < length && data[i] != '}') {
            std::string key, value;
            if (!quoted(key) || !quoted(value)) return false;
            if (key == "classname") entity.classname = value;
            entity.keyvalues[std::move(key)] = std::move(value);
            skip();
        }
        if (i == length) return false;
        ++i;
        if (!entity.classname.empty()) parsed.push_back(std::move(entity));
        skip();
    }
    outEntities.swap(parsed);
    return true;
}
