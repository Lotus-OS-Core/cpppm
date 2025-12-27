#include "manifest.hpp"
#include <fstream>
#include <iostream>

namespace CPMPM {

Manifest Manifest::createDefault(const std::string& projectName) {
    Manifest m;
    m.name = projectName;
    m.version = "1.0.0";
    m.description = "";
    m.entryPoint = "main.cpp";
    return m;
}

bool Manifest::save(const std::string& path) const {
    try {
        nlohmann::json j = toJson();
        std::ofstream file(path);
        if (!file.is_open()) {
            return false;
        }
        file << j.dump(4) << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to save manifest: " << e.what() << std::endl;
        return false;
    }
}

std::optional<Manifest> Manifest::load(const std::string& path) {
    try {
        std::ifstream file(path);
        if (!file.is_open()) {
            return std::nullopt;
        }
        nlohmann::json j;
        file >> j;
        return fromJson(j);
    } catch (const std::exception& e) {
        std::cerr << "Failed to load manifest: " << e.what() << std::endl;
        return std::nullopt;
    }
}

nlohmann::json Manifest::toJson() const {
    nlohmann::json j;
    j["name"] = name;
    j["version"] = version;
    if (!description.empty()) j["description"] = description;
    if (!entryPoint.empty()) j["main"] = entryPoint;
    
    j["dependencies"] = nlohmann::json::object();
    for (const auto& [name, dep] : dependencies) {
        nlohmann::json depObj;
        depObj["version"] = dep.version;
        if (!dep.url.empty()) depObj["url"] = dep.url;
        j["dependencies"][name] = depObj;
    }
    
    j["devDependencies"] = nlohmann::json::object();
    for (const auto& [name, dep] : devDependencies) {
        nlohmann::json depObj;
        depObj["version"] = dep.version;
        if (!dep.url.empty()) depObj["url"] = dep.url;
        j["devDependencies"][name] = depObj;
    }
    
    if (!scripts.empty()) {
        j["scripts"] = nlohmann::json::object();
        for (const auto& [key, value] : scripts) {
            j["scripts"][key] = value;
        }
    }
    
    return j;
}

Manifest Manifest::fromJson(const nlohmann::json& j) {
    Manifest m;
    m.name = j.value("name", "unnamed");
    m.version = j.value("version", "1.0.0");
    m.description = j.value("description", "");
    m.entryPoint = j.value("main", "main.cpp");
    
    if (j.contains("dependencies")) {
        for (const auto& [name, dep] : j["dependencies"].items()) {
            Dependency d;
            d.version = dep.value("version", "*");
            d.url = dep.value("url", "");
            m.dependencies[name] = d;
        }
    }
    
    if (j.contains("devDependencies")) {
        for (const auto& [name, dep] : j["devDependencies"].items()) {
            Dependency d;
            d.version = dep.value("version", "*");
            d.url = dep.value("url", "");
            m.devDependencies[name] = d;
        }
    }
    
    if (j.contains("scripts")) {
        for (const auto& [key, value] : j["scripts"].items()) {
            m.scripts[key] = value.get<std::string>();
        }
    }
    
    return m;
}

Manifest ManifestParser::parse(const std::string& jsonContent) {
    nlohmann::json j = nlohmann::json::parse(jsonContent);
    return Manifest::fromJson(j);
}

std::string ManifestParser::serialize(const Manifest& manifest) {
    return manifest.toJson().dump(4);
}

std::string ManifestParser::createJson(const std::string& name, const std::string& version) {
    Manifest m = Manifest::createDefault(name);
    m.version = version;
    return serialize(m);
}

} // namespace CPMPM
