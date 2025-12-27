#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdlib>

#include "cli.hpp"
#include "manifest.hpp"
#include "resolver.hpp"
#include "fetcher.hpp"
#include "filesystem.hpp"
#include "cmake_gen.hpp"

namespace fs = std::filesystem;

using namespace CPMPM;

class PackageManager {
public:
    explicit PackageManager(const std::string& projectRoot) 
        : fsManager(projectRoot),
          fetcher("https://registry.cpppm.org") {}
    
    int initialize() {
        std::string projectName = fs::path(fs::current_path()).filename().string();
        Manifest manifest = Manifest::createDefault(projectName);
        
        std::string manifestPath = fs::current_path() / "cpppm.json";
        if (fs::exists(manifestPath)) {
            std::cerr << "cpppm.json already exists!" << std::endl;
            return 1;
        }
        
        if (manifest.save(manifestPath.string())) {
            std::cout << "Created cpppm.json" << std::endl;
            
            // Create modules directory
            fs::create_directories(FileSystemManager::getModulesDirectory(
                fs::current_path().string()));
            
            return 0;
        }
        return 1;
    }
    
    int add(const std::string& name, const std::string& version, const std::string& url) {
        std::string manifestPath = (fs::current_path() / "cpppm.json").string();
        auto manifestOpt = Manifest::load(manifestPath);
        
        if (!manifestOpt.has_value()) {
            std::cerr << "No cpppm.json found. Run 'cpppm init' first." << std::endl;
            return 1;
        }
        
        Manifest manifest = manifestOpt.value();
        
        // Check if already exists
        if (manifest.dependencies.count(name)) {
            std::cerr << "Package " << name << " already in dependencies." << std::endl;
            return 1;
        }
        
        // Add to manifest
        Dependency dep;
        dep.version = version;
        dep.url = url;
        manifest.dependencies[name] = dep;
        
        if (!manifest.save(manifestPath)) {
            return 1;
        }
        
        std::cout << "Added " << name << "@" << version << " to dependencies." << std::endl;
        
        return install();
    }
    
    int remove(const std::string& name) {
        std::string manifestPath = (fs::current_path() / "cpppm.json").string();
        auto manifestOpt = Manifest::load(manifestPath);
        
        if (!manifestOpt.has_value()) {
            std::cerr << "No cpppm.json found." << std::endl;
            return 1;
        }
        
        Manifest manifest = manifestOpt.value();
        
        if (!manifest.dependencies.count(name) && !manifest.devDependencies.count(name)) {
            std::cerr << "Package " << name << " not found in dependencies." << std::endl;
            return 1;
        }
        
        manifest.dependencies.erase(name);
        manifest.devDependencies.erase(name);
        
        if (!manifest.save(manifestPath)) {
            return 1;
        }
        
        // Remove from filesystem
        fsManager.removePackage(name);
        
        return 0;
    }
    
    int install() {
        std::string manifestPath = (fs::current_path() / "cpppm.json").string();
        auto manifestOpt = Manifest::load(manifestPath);
        
        if (!manifestOpt.has_value()) {
            std::cerr << "No cpppm.json found. Run 'cpppm init' first." << std::endl;
            return 1;
        }
        
        Manifest manifest = manifestOpt.value();
        
        std::cout << "Installing dependencies for " << manifest.name << "..." << std::endl;
        
        // Resolve dependencies
        DependencyResolver resolver;
        auto result = resolver.resolve(manifest);
        
        if (!result.success) {
            std::cerr << "Dependency resolution failed:" << std::endl;
            for (const auto& conflict : result.conflicts) {
                std::cerr << "  - " << conflict << std::endl;
            }
            return 1;
        }
        
        // Install packages
        std::vector<InstalledPackage> installed;
        
        for (const auto& pkg : result.packages) {
            std::cout << "Installing " << pkg.name << "@" << pkg.version.toString() << "..." << std::endl;
            
            // Download package
            auto download = fetcher.download(pkg.name, pkg.version.toString());
            
            if (download.has_value()) {
                // Install to version-isolated directory
                fsManager.installPackage(download->localPath, pkg.name, pkg.version.toString());
                
                // Create installed package record
                InstalledPackage ipkg;
                ipkg.name = pkg.name;
                ipkg.version = pkg.version.toString();
                ipkg.path = FileSystemManager::getPackagePath(
                    fs::current_path().string(), pkg.name, pkg.version.toString());
                ipkg.isDev = pkg.isDev;
                installed.push_back(ipkg);
            } else {
                std::cerr << "Failed to download " << pkg.name << "@" << pkg.version.toString() << std::endl;
            }
        }
        
        // Save lockfile
        fsManager.saveLockfile(installed);
        
        // Generate CMake config
        std::string cmakeContent = CMakeGenerator::generateConfig(installed, manifest.name);
        CMakeGenerator::writeConfigFile("cppmp_deps.cmake", cmakeContent);
        
        std::cout << "Installation complete!" << std::endl;
        std::cout << installed.size() << " packages installed." << std::endl;
        
        return 0;
    }
    
    int list() {
        auto packages = fsManager.listInstalled();
        
        if (packages.empty()) {
            std::cout << "No packages installed." << std::endl;
            return 0;
        }
        
        std::cout << "Installed packages:" << std::endl;
        for (const auto& pkg : packages) {
            std::cout << "  " << pkg.name << "@" << pkg.version;
            if (pkg.isDev) std::cout << " (dev)";
            std::cout << std::endl;
        }
        
        return 0;
    }
    
    int clean() {
        return fsManager.clean() ? 0 : 1;
    }
    
private:
    FileSystemManager fsManager;
    Fetcher fetcher;
};

int main(int argc, char* argv[]) {
    std::cout << "C++ Package Manager (CppPM) v1.0.0" << std::endl;
    std::cout << "===================================" << std::endl << std::endl;
    
    auto command = CLI::parse(argc, argv);
    
    if (command.type == CommandType::UNKNOWN) {
        CLI::printUsage(argv[0]);
        return 1;
    }
    
    // Change to project directory (where cpppm.json is located)
    fs::path projectDir = fs::current_path();
    
    PackageManager pm(projectDir.string());
    
    int result = 0;
    
    switch (command.type) {
        case CommandType::INIT:
            result = pm.initialize();
            break;
            
        case CommandType::ADD:
            if (command.packageName.empty() || command.packageVersion.empty()) {
                std::cerr << "Usage: cpppm add <name> <version> [url]" << std::endl;
                result = 1;
            } else {
                std::string url = command.packageUrl.empty() 
                    ? "https://github.com/" + command.packageName + "/" + command.packageName + ".git"
                    : command.packageUrl;
                result = pm.add(command.packageName, command.packageVersion, url);
            }
            break;
            
        case CommandType::REMOVE:
            if (command.packageName.empty()) {
                std::cerr << "Usage: cpppm remove <name>" << std::endl;
                result = 1;
            } else {
                result = pm.remove(command.packageName);
            }
            break;
            
        case CommandType::INSTALL:
            result = pm.install();
            break;
            
        case CommandType::LIST:
            result = pm.list();
            break;
            
        case CommandType::CLEAN:
            result = pm.clean();
            break;
            
        default:
            std::cerr << "Command not implemented." << std::endl;
            result = 1;
            break;
    }
    
    return result;
}
