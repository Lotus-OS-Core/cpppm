#ifndef CMAKE_GEN_HPP
#define CMAKE_GEN_HPP

#include <string>
#include <vector>
#include "filesystem.hpp"

namespace CPMPM {

class CMakeGenerator {
public:
    static std::string generateConfig(const std::vector<InstalledPackage>& packages,
                                      const std::string& projectName);
    static std::string generatePackageConfig(const InstalledPackage& package);
    static bool writeConfigFile(const std::string& path, const std::string& content);
    
    // Generate Find<Package>.cmake module
    static std::string generateFindModule(const InstalledPackage& package);
    
    // Generate package configuration for config-mode discovery
    static std::string generatePackageConfigFile(const InstalledPackage& package);
};

} // namespace CPMPM

#endif // CMAKE_GEN_HPP
