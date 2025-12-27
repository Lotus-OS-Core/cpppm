#ifndef FILESYSTEM_HPP
#define FILESYSTEM_HPP

#include <string>
#include <vector>
#include <filesystem>

namespace CPMPM {

struct InstalledPackage {
    std::string name;
    std::string version;
    std::string path;
    std::vector<std::string> includeDirs;
    std::vector<std::string> libDirs;
    std::vector<std::string> dependencies;
    bool isDev = false;
};

class FileSystemManager {
public:
    explicit FileSystemManager(const std::string& projectRoot);
    
    // Version containerization - each version in isolated directory
    bool createVersionDirectory(const std::string& packageName, const std::string& version);
    bool installPackage(const std::string& sourcePath, const std::string& packageName, 
                        const std::string& version);
    bool removePackage(const std::string& packageName, const std::string& version);
    bool removePackage(const std::string& packageName);
    
    std::vector<InstalledPackage> listInstalled();
    std::vector<InstalledPackage> listInstalled(const std::string& packageName);
    
    // Node_modules style directory structure
    static std::string getModulesDirectory(const std::string& projectRoot);
    static std::string getPackagePath(const std::string& projectRoot, 
                                      const std::string& packageName, 
                                      const std::string& version);
    
    // Lockfile management
    bool saveLockfile(const std::vector<InstalledPackage>& packages);
    std::vector<InstalledPackage> loadLockfile();
    
    // Script execution
    bool runScript(const std::string& script, const std::string& workingDir);
    
    // Cleanup
    bool clean();
    
private:
    std::string projectRoot;
    std::string modulesDir;
    std::string lockfilePath;
    
    std::vector<InstalledPackage> scanInstalledPackages();
    std::string extractPackageInfo(const std::string& packagePath);
};

} // namespace CPMPM

#endif // FILESYSTEM_HPP
