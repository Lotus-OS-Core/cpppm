#ifndef FETCHER_HPP
#define FETCHER_HPP

#include <string>
#include <vector>
#include <optional>

namespace CPMPM {

struct PackageDownload {
    std::string name;
    std::string version;
    std::string url;
    std::string localPath;
    std::vector<std::string> files;
};

class Fetcher {
public:
    explicit Fetcher(const std::string& registryUrl = "https://registry.cpppm.org");
    
    std::optional<PackageDownload> download(const std::string& name, 
                                            const std::string& version);
    bool downloadTo(const std::string& name, const std::string& version,
                    const std::string& targetPath);
    
    std::vector<std::string> getPackageUrls(const std::string& name);
    std::vector<std::string> getVersionUrls(const std::string& name, 
                                            const std::string& version);
    
    void setCacheDirectory(const std::string& path);
    void setTimeout(int seconds);
    
private:
    std::string registryUrl;
    std::string cacheDirectory;
    int timeout = 30;
    
    std::string buildRegistryUrl(const std::string& name);
    bool extractTarball(const std::vector<uint8_t>& data, const std::string& targetDir);
    bool cloneGitRepo(const std::string& url, const std::string& tag, 
                      const std::string& targetDir);
};

} // namespace CPMPM

#endif // FETCHER_HPP
