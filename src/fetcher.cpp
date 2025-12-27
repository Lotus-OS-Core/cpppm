#include "fetcher.hpp"
#include <curl/curl.h>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstdlib>

namespace CPMPM {

Fetcher::Fetcher(const std::string& registryUrl) 
    : registryUrl(registryUrl) {
    // Initialize curl global state
    curl_global_init(CURL_GLOBAL_ALL);
}

void Fetcher::setCacheDirectory(const std::string& path) {
    cacheDirectory = path;
    std::filesystem::create_directories(path);
}

void Fetcher::setTimeout(int seconds) {
    timeout = seconds;
}

std::string Fetcher::buildRegistryUrl(const std::string& name) {
    return registryUrl + "/" + name;
}

struct MemoryStruct {
    char* memory;
    size_t size;
    
    MemoryStruct() : memory(nullptr), size(0) {}
    
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        size_t realsize = size * nmemb;
        MemoryStruct* mem = static_cast<MemoryStruct*>(userp);
        char* ptr = static_cast<char*>(realloc(mem->memory, mem->size + realsize + 1));
        if (!ptr) {
            std::cerr << "Out of memory" << std::endl;
            return 0;
        }
        mem->memory = ptr;
        memcpy(&(mem->memory[mem->size]), contents, realsize);
        mem->size += realsize;
        mem->memory[mem->size] = 0;
        return realsize;
    }
};

std::vector<std::string> Fetcher::getPackageUrls(const std::string& name) {
    std::vector<std::string> urls;
    
    // GitHub format
    urls.push_back("https://github.com/" + name + "/" + name + ".git");
    urls.push_back("https://github.com/cpp-pm/" + name + ".git");
    urls.push_back("https://github.com/fmtlib/" + name + ".git");
    
    return urls;
}

std::vector<std::string> Fetcher::getVersionUrls(const std::string& name, 
                                                  const std::string& version) {
    std::vector<std::string> urls;
    
    // Try different archive URLs
    urls.push_back("https://github.com/" + name + "/" + name + "/archive/refs/tags/v" + version + ".tar.gz");
    urls.push_back("https://github.com/" + name + "/archive/refs/tags/" + version + ".tar.gz");
    
    // npm registry format
    urls.push_back(registryUrl + "/" + name + "/-/" + name + "-" + version + ".tgz");
    
    return urls;
}

bool Fetcher::downloadTo(const std::string& name, const std::string& version,
                         const std::string& targetPath) {
    std::filesystem::create_directories(targetPath);
    
    auto urls = getVersionUrls(name, version);
    
    for (const auto& url : urls) {
        CURL* curl = curl_easy_init();
        if (!curl) continue;
        
        MemoryStruct chunk;
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, MemoryStruct::WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &chunk);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        
        CURLcode res = curl_easy_perform(curl);
        curl_easy_cleanup(curl);
        
        if (res == CURLE_OK && chunk.size > 0) {
            // Check if it's a valid tarball by magic bytes
            bool isValid = (chunk.memory[0] == 0x1f && chunk.memory[1] == 0x8b) ||  // gzip
                          (chunk.memory[0] == 0x42 && chunk.memory[1] == 0x5a) ||  // bz2
                          (chunk.memory[0] == 0x50 && chunk.memory[1] == 0x4b);    // zip
            
            if (isValid || url.find(".tgz") != std::string::npos || 
                url.find(".tar.gz") != std::string::npos) {
                // Save to file
                std::string archivePath = targetPath + "/archive.tar.gz";
                std::ofstream file(archivePath, std::ios::binary);
                if (file.is_open()) {
                    file.write(chunk.memory, chunk.size);
                    file.close();
                    
                    // Extract
                    if (extractTarball(std::vector<uint8_t>(chunk.memory, chunk.memory + chunk.size), 
                                       targetPath)) {
                        std::cout << "Downloaded " << name << "@" << version << " from " << url << std::endl;
                        free(chunk.memory);
                        return true;
                    }
                }
            }
        }
        
        free(chunk.memory);
    }
    
    std::cerr << "Failed to download " << name << "@" << version << std::endl;
    return false;
}

bool Fetcher::extractTarball(const std::vector<uint8_t>& data, const std::string& targetDir) {
    // Simple extraction using system tar command
    // In production, use libarchive for portable tar extraction
    std::string dataFile = targetDir + "/data.tar.gz";
    std::ofstream file(dataFile, std::ios::binary);
    if (!file.is_open()) return false;
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    file.close();
    
    // Extract using tar
    std::string cmd = "cd " + targetDir + " && tar -xzf data.tar.gz --strip-components=1 && rm data.tar.gz";
    int result = system(cmd.c_str());
    
    return result == 0;
}

bool Fetcher::cloneGitRepo(const std::string& url, const std::string& tag,
                           const std::string& targetDir) {
    std::filesystem::create_directories(targetDir);
    
    std::string cmd = "git clone --depth 1 --branch " + tag + " " + url + " " + targetDir + " 2>/dev/null";
    int result = system(cmd.c_str());
    
    return result == 0;
}

std::optional<PackageDownload> Fetcher::download(const std::string& name, 
                                                  const std::string& version) {
    PackageDownload download;
    download.name = name;
    download.version = version;
    
    std::string targetPath = cacheDirectory + "/" + name + "/" + version;
    
    if (std::filesystem::exists(targetPath)) {
        download.localPath = targetPath;
        return download;  // Already cached
    }
    
    if (downloadTo(name, version, targetPath)) {
        download.localPath = targetPath;
        return download;
    }
    
    return std::nullopt;
}

} // namespace CPMPM
