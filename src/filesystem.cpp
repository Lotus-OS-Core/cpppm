#include "filesystem.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <nlohmann/json.hpp>

namespace CPMPM {

FileSystemManager::FileSystemManager(const std::string& root) 
    : projectRoot(root), 
      modulesDir(getModulesDirectory(root)),
      lockfilePath(projectRoot + "/cpppm.lock") {}

std::string FileSystemManager::getModulesDirectory(const std::string& projectRoot) {
    return projectRoot + "/.cpp_modules";
}

std::string FileSystemManager::getPackagePath(const std::string& projectRoot,
                                               const std::string& packageName,
                                               const std::string& version) {
    return getModulesDirectory(projectRoot) + "/" + packageName + "/" + version;
}

bool FileSystemManager::createVersionDirectory(const std::string& packageName, 
                                                const std::string& version) {
    std::string path = modulesDir + "/" + packageName + "/" + version;
    return std::filesystem::create_directories(path);
}

bool FileSystemManager::installPackage(const std::string& sourcePath, 
                                        const std::string& packageName,
                                        const std::string& version) {
    std::string targetPath = getPackagePath(projectRoot, packageName, version);
    
    // Create version-isolated directory
    if (!createVersionDirectory(packageName, version)) {
        std::cerr << "Failed to create directory for " << packageName << "@" << version << std::endl;
        return false;
    }
    
    // Copy package contents
    try {
        if (std::filesystem::exists(sourcePath)) {
            std::filesystem::copy(sourcePath, targetPath, 
                                   std::filesystem::copy_options::recursive |
                                   std::filesystem::copy_options::overwrite_existing);
        }
        
        std::cout << "Installed " << packageName << "@" << version << " to " << targetPath << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to install package: " << e.what() << std::endl;
        return false;
    }
}

bool FileSystemManager::removePackage(const std::string& packageName, 
                                       const std::string& version) {
    std::string path = getPackagePath(projectRoot, packageName, version);
    
    if (!std::filesystem::exists(path)) {
        std::cerr << "Package not found: " << packageName << "@" << version << std::endl;
        return false;
    }
    
    try {
        std::filesystem::remove_all(path);
        std::cout << "Removed " << packageName << "@" << version << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to remove package: " << e.what() << std::endl;
        return false;
    }
}

bool FileSystemManager::removePackage(const std::string& packageName) {
    std::string packageDir = modulesDir + "/" + packageName;
    
    if (!std::filesystem::exists(packageDir)) {
        std::cerr << "Package not found: " << packageName << std::endl;
        return false;
    }
    
    try {
        std::filesystem::remove_all(packageDir);
        std::cout << "Removed " << packageName << " (all versions)" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to remove package: " << e.what() << std::endl;
        return false;
    }
}

std::vector<InstalledPackage> FileSystemManager::listInstalled() {
    return scanInstalledPackages();
}

std::vector<InstalledPackage> FileSystemManager::listInstalled(const std::string& packageName) {
    std::vector<InstalledPackage> result;
    auto all = scanInstalledPackages();
    
    for (const auto& pkg : all) {
        if (pkg.name == packageName) {
            result.push_back(pkg);
        }
    }
    
    return result;
}

std::vector<InstalledPackage> FileSystemManager::scanInstalledPackages() {
    std::vector<InstalledPackage> packages;
    
    if (!std::filesystem::exists(modulesDir)) {
        return packages;
    }
    
    try {
        for (const auto& packageDir : std::filesystem::directory_iterator(modulesDir)) {
            if (!packageDir.is_directory()) continue;
            
            std::string packageName = packageDir.path().filename().string();
            
            for (const auto& versionDir : std::filesystem::directory_iterator(packageDir)) {
                if (!versionDir.is_directory()) continue;
                
                std::string version = versionDir.path().filename().string();
                
                InstalledPackage pkg;
                pkg.name = packageName;
                pkg.version = version;
                pkg.path = versionDir.path().string();
                
                // Scan for include and lib directories
                for (const auto& entry : std::filesystem::recursive_directory_iterator(versionDir)) {
                    if (entry.is_directory()) {
                        std::string name = entry.path().filename().string();
                        if (name == "include") {
                            pkg.includeDirs.push_back(entry.path().string());
                        } else if (name == "lib" || name == "build") {
                            pkg.libDirs.push_back(entry.path().string());
                        }
                    }
                }
                
                packages.push_back(pkg);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error scanning packages: " << e.what() << std::endl;
    }
    
    return packages;
}

bool FileSystemManager::saveLockfile(const std::vector<InstalledPackage>& packages) {
    nlohmann::json j;
    j["version"] = 1;
    j["packages"] = nlohmann::json::array();
    
    for (const auto& pkg : packages) {
        nlohmann::json pkgJson;
        pkgJson["name"] = pkg.name;
        pkgJson["version"] = pkg.version;
        pkgJson["path"] = pkg.path;
        pkgJson["isDev"] = pkg.isDev;
        j["packages"].push_back(pkgJson);
    }
    
    std::ofstream file(lockfilePath);
    if (!file.is_open()) {
        std::cerr << "Failed to save lockfile" << std::endl;
        return false;
    }
    
    file << j.dump(4) << std::endl;
    std::cout << "Saved lockfile to " << lockfilePath << std::endl;
    return true;
}

std::vector<InstalledPackage> FileSystemManager::loadLockfile() {
    std::vector<InstalledPackage> packages;
    
    if (!std::filesystem::exists(lockfilePath)) {
        return packages;
    }
    
    try {
        std::ifstream file(lockfilePath);
        nlohmann::json j;
        file >> j;
        
        if (j.contains("packages")) {
            for (const auto& pkgJson : j["packages"]) {
                InstalledPackage pkg;
                pkg.name = pkgJson["name"];
                pkg.version = pkgJson["version"];
                pkg.path = pkgJson["path"];
                pkg.isDev = pkgJson.value("isDev", false);
                packages.push_back(pkg);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to load lockfile: " << e.what() << std::endl;
    }
    
    return packages;
}

bool FileSystemManager::runScript(const std::string& script, 
                                   const std::string& workingDir) {
    if (script.empty()) return true;
    
    // Security: only allow specific scripts
    if (script.find(';') != std::string::npos || 
        script.find('|') != std::string::npos ||
        script.find('$') != std::string::npos) {
        std::cerr << "Invalid characters in script" << std::endl;
        return false;
    }
    
    int result = system(script.c_str());
    return result == 0;
}

bool FileSystemManager::clean() {
    if (!std::filesystem::exists(modulesDir)) {
        return true;
    }
    
    try {
        std::filesystem::remove_all(modulesDir);
        std::cout << "Cleaned .cpp_modules directory" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to clean: " << e.what() << std::endl;
        return false;
    }
}

} // namespace CPMPM
