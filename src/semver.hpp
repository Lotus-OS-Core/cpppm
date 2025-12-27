#ifndef SEMVER_HPP
#define SEMVER_HPP

#include <string>
#include <optional>
#include <vector>

namespace CPMPM {

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    std::string prerelease;
    std::string build;
    
    static std::optional<Version> parse(const std::string& str);
    std::string toString() const;
    int compare(const Version& other) const;
    bool operator==(const Version& other) const;
    bool operator<(const Version& other) const;
    bool operator<=(const Version& other) const;
    bool operator>(const Version& other) const;
    bool operator>=(const Version& other) const;
};

struct VersionRange {
    std::optional<Version> min;
    std::optional<Version> max;
    bool includeMin = true;
    bool includeMax = true;
    std::vector<std::pair<Version, Version>> ranges;
    
    static std::optional<VersionRange> parse(const std::string& str);
    bool satisfies(const Version& v) const;
};

class SemVer {
public:
    static int compare(const Version& a, const Version& b);
    static bool satisfies(const Version& version, const std::string& range);
    static std::vector<Version> sortVersions(std::vector<Version> versions);
    static std::optional<Version> findBestMatch(const std::vector<Version>& available, 
                                                const std::string& range);
};

} // namespace CPMPM

#endif // SEMVER_HPP
