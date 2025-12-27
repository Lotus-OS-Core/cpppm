#ifndef RESOLVER_HPP
#define RESOLVER_HPP

#include "manifest.hpp"
#include "semver.hpp"
#include <string>
#include <vector>
#include <map>
#include <set>
#include <stdexcept>

namespace CPMPM {

struct ResolvedPackage {
    std::string name;
    Version version;
    std::string url;
    std::vector<ResolvedPackage> dependencies;
    bool isDev = false;
};

struct ResolutionResult {
    std::vector<ResolvedPackage> packages;
    std::vector<std::string> conflicts;
    bool success = true;
};

struct ConflictError : public std::runtime_error {
    std::string package1;
    std::string package2;
    Version version1;
    Version version2;
    
    ConflictError(const std::string& msg, const std::string& p1, const std::string& p2,
                  const Version& v1, const Version& v2)
        : std::runtime_error(msg), package1(p1), package2(p2), version1(v1), version2(v2) {}
};

class DependencyResolver {
public:
    explicit DependencyResolver(const std::string& registryUrl = "https://registry.cpppm.org");
    
    ResolutionResult resolve(const Manifest& manifest);
    void setRegistryUrl(const std::string& url);
    
private:
    std::string registryUrl;
    std::map<std::string, std::vector<Version>> cachedVersions;
    std::map<std::string, std::map<Version, Dependency>> cachedMetadata;
    
    ResolutionResult resolveRecursive(const std::string& name, 
                                      const std::string& versionRange,
                                      std::map<std::string, Version>& resolved,
                                      std::set<std::string>& visiting);
    
    std::vector<Version> fetchAvailableVersions(const std::string& package);
    std::optional<Dependency> fetchMetadata(const std::string& package, const Version& version);
    void detectAndReportConflicts(const std::map<std::string, Version>& resolved);
};

} // namespace CPMPM

#endif // RESOLVER_HPP
