#ifndef MANIFEST_HPP
#define MANIFEST_HPP

#include <string>
#include <map>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>

namespace CPMPM {

struct Dependency {
    std::string version;
    std::string url;
    std::map<std::string, std::string> conditions;
};

struct Manifest {
    std::string name;
    std::string version;
    std::string description;
    std::string entryPoint;
    std::map<std::string, Dependency> dependencies;
    std::map<std::string, Dependency> devDependencies;
    std::map<std::string, std::string> scripts;
    std::map<std::string, std::string> tags;
    
    static Manifest createDefault(const std::string& projectName);
    bool save(const std::string& path) const;
    static std::optional<Manifest> load(const std::string& path);
    nlohmann::json toJson() const;
    static Manifest fromJson(const nlohmann::json& j);
};

class ManifestParser {
public:
    static Manifest parse(const std::string& jsonContent);
    static std::string serialize(const Manifest& manifest);
    static std::string createJson(const std::string& name, const std::string& version);
};

} // namespace CPMPM

#endif // MANIFEST_HPP
