#include "resolver.hpp"
#include <algorithm>
#include <iostream>

namespace CPMPM {

DependencyResolver::DependencyResolver(const std::string& registryUrl) 
    : registryUrl(registryUrl) {}

void DependencyResolver::setRegistryUrl(const std::string& url) {
    registryUrl = url;
}

ResolutionResult DependencyResolver::resolve(const Manifest& manifest) {
    ResolutionResult result;
    std::map<std::string, Version> resolved;
    std::set<std::string> visiting;
    
    // Resolve regular dependencies
    for (const auto& [name, dep] : manifest.dependencies) {
        auto r = resolveRecursive(name, dep.version, resolved, visiting);
        if (!r.success) {
            result.success = false;
            result.conflicts = r.conflicts;
            return result;
        }
        result.packages.insert(result.packages.end(), r.packages.begin(), r.packages.end());
    }
    
    // Resolve dev dependencies
    for (const auto& [name, dep] : manifest.devDependencies) {
        auto r = resolveRecursive(name, dep.version, resolved, visiting);
        if (!r.success) {
            result.success = false;
            result.conflicts = r.conflicts;
            return result;
        }
        for (auto& pkg : r.packages) {
            pkg.isDev = true;
        }
        result.packages.insert(result.packages.end(), r.packages.begin(), r.packages.end());
    }
    
    return result;
}

ResolutionResult DependencyResolver::resolveRecursive(const std::string& name,
                                                      const std::string& versionRange,
                                                      std::map<std::string, Version>& resolved,
                                                      std::set<std::string>& visiting) {
    ResolutionResult result;
    
    // Check for circular dependency
    if (visiting.count(name)) {
        return result;  // Allow circular for now, simplified
    }
    
    // If already resolved with compatible version, use it
    auto it = resolved.find(name);
    if (it != resolved.end()) {
        // Check if the existing resolution satisfies the new range
        if (SemVer::satisfies(it->second, versionRange)) {
            return result;  // Already resolved compatibly
        } else {
            // Conflict!
            result.success = false;
            result.conflicts.push_back("Conflict: " + name + " required " + versionRange + 
                                       " but already resolved to " + it->second.toString());
            return result;
        }
    }
    
    visiting.insert(name);
    
    // Fetch available versions for this package
    auto available = fetchAvailableVersions(name);
    if (available.empty()) {
        result.success = false;
        result.conflicts.push_back("Package not found: " + name);
        visiting.erase(name);
        return result;
    }
    
    // Find best matching version
    auto bestVersion = SemVer::findBestMatch(available, versionRange);
    if (!bestVersion.has_value()) {
        result.success = false;
        result.conflicts.push_back("No matching version for " + name + "@" + versionRange);
        visiting.erase(name);
        return result;
    }
    
    Version selectedVersion = *bestVersion;
    resolved[name] = selectedVersion;
    
    // Fetch metadata for selected version
    auto metadata = fetchMetadata(name, selectedVersion);
    if (metadata.has_value()) {
        // Resolve transitive dependencies
        for (const auto& [depName, depVersion] : metadata->conditions) {
            auto r = resolveRecursive(depName, depVersion, resolved, visiting);
            if (!r.success) {
                result.success = false;
                result.conflicts.insert(result.conflicts.end(), r.conflicts.begin(), r.conflicts.end());
                visiting.erase(name);
                return result;
            }
            result.packages.insert(result.packages.end(), r.packages.begin(), r.packages.end());
        }
    }
    
    // Add this package to results
    ResolvedPackage pkg;
    pkg.name = name;
    pkg.version = selectedVersion;
    pkg.url = metadata.has_value() ? metadata->url : "";
    result.packages.push_back(pkg);
    
    visiting.erase(name);
    return result;
}

std::vector<Version> DependencyResolver::fetchAvailableVersions(const std::string& package) {
    // Check cache first
    if (cachedVersions.count(package)) {
        return cachedVersions[package];
    }
    
    // In real implementation, fetch from registry
    // For now, return empty (would be populated by fetcher)
    std::vector<Version> versions;
    
    // Simulate some common versions for testing
    if (package == "fmt") {
        versions.push_back(Version{8, 1, 1});
        versions.push_back(Version{9, 0, 0});
        versions.push_back(Version{10, 0, 0});
    } else if (package == "spdlog") {
        versions.push_back(Version{1, 11, 0});
        versions.push_back(Version{1, 12, 0});
    }
    
    cachedVersions[package] = versions;
    return versions;
}

std::optional<Dependency> DependencyResolver::fetchMetadata(const std::string& package, 
                                                            const Version& version) {
    std::string key = package + "@" + version.toString();
    
    // Check cache
    if (cachedMetadata.count(package) && cachedMetadata[package].count(version)) {
        return cachedMetadata[package][version];
    }
    
    // In real implementation, fetch from registry
    // For now, return empty dependency (no transitive deps)
    Dependency dep;
    dep.version = version.toString();
    
    // Cache it
    cachedMetadata[package][version] = dep;
    
    return dep;
}

void DependencyResolver::detectAndReportConflicts(const std::map<std::string, Version>& resolved) {
    // In a full implementation, this would detect conflicts between
    // different requirements for the same package
    // Simplified version already handles basic conflicts in resolveRecursive
}

} // namespace CPMPM
