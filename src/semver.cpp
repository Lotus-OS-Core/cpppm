#include "semver.hpp"
#include <regex>
#include <algorithm>
#include <sstream>

namespace CPMPM {

std::optional<Version> Version::parse(const std::string& str) {
    std::regex semverRegex(R"(^(\d+)\.(\d+)\.(\d+)(?:-([0-9A-Za-z-]+))?(?:\+([0-9A-Za-z-]+))?$)");
    std::smatch match;
    
    if (!std::regex_match(str, match, semverRegex)) {
        return std::nullopt;
    }
    
    Version v;
    v.major = std::stoi(match[1]);
    v.minor = std::stoi(match[2]);
    v.patch = std::stoi(match[3]);
    
    if (match[4].matched) {
        v.prerelease = match[4];
    }
    if (match[5].matched) {
        v.build = match[5];
    }
    
    return v;
}

std::string Version::toString() const {
    std::ostringstream oss;
    oss << major << "." << minor << "." << patch;
    if (!prerelease.empty()) {
        oss << "-" << prerelease;
    }
    if (!build.empty()) {
        oss << "+" << build;
    }
    return oss.str();
}

int Version::compare(const Version& other) const {
    if (major != other.major) return major - other.major;
    if (minor != other.minor) return minor - other.minor;
    if (patch != other.patch) return patch - other.patch;
    
    // Prerelease comparison
    if (prerelease.empty() && other.prerelease.empty()) return 0;
    if (prerelease.empty()) return 1;  // Release > Prerelease
    if (other.prerelease.empty()) return -1;
    
    return prerelease.compare(other.prerelease);
}

bool Version::operator==(const Version& other) const {
    return compare(other) == 0;
}

bool Version::operator<(const Version& other) const {
    return compare(other) < 0;
}

bool Version::operator<=(const Version& other) const {
    return compare(other) <= 0;
}

bool Version::operator>(const Version& other) const {
    return compare(other) > 0;
}

bool Version::operator>=(const Version& other) const {
    return compare(other) >= 0;
}

std::optional<VersionRange> VersionRange::parse(const std::string& str) {
    VersionRange range;
    
    // Handle exact version
    auto exactVersion = Version::parse(str);
    if (exactVersion.has_value()) {
        range.min = exactVersion;
        range.max = exactVersion;
        range.includeMin = true;
        range.includeMax = true;
        return range;
    }
    
    // Handle caret ^1.2.3
    std::regex caretRegex(R"(^\^(\d+)\.(\d+)\.(\d+)$)");
    std::smatch match;
    if (std::regex_match(str, match, caretRegex)) {
        range.min = Version::parse(str.substr(1));
        range.max = Version{std::stoi(match[1]) + 1, 0, 0};
        range.includeMin = true;
        range.includeMax = false;
        return range;
    }
    
    // Handle tilde ~1.2.3
    std::regex tildeRegex(R"(^~(\d+)\.(\d+)\.(\d+)$)");
    if (std::regex_match(str, match, tildeRegex)) {
        range.min = Version::parse(str.substr(1));
        range.max = Version{std::stoi(match[1]), std::stoi(match[2]) + 1, 0};
        range.includeMin = true;
        range.includeMax = false;
        return range;
    }
    
    // Handle ranges >=1.0.0 <2.0.0
    std::regex rangeRegex(R"(^(>=|>|<=|<|=)?(\d+)\.(\d+)\.(\d+)$)");
    if (std::regex_match(str, match, rangeRegex)) {
        auto v = Version::parse(match[2].str() + "." + match[3].str() + "." + match[4].str());
        if (!v.has_value()) return std::nullopt;
        
        std::string comparator = match[1].str();
        if (comparator == ">=" || comparator == "") {
            range.min = v;
            range.includeMin = true;
        } else if (comparator == ">") {
            range.min = v;
            range.includeMin = false;
        } else if (comparator == "<=") {
            range.max = v;
            range.includeMax = true;
        } else if (comparator == "<") {
            range.max = v;
            range.includeMax = false;
        }
        return range;
    }
    
    // Handle wildcard * or x.y.z
    if (str == "*" || str == "x" || str == "latest") {
        range.min = Version{0, 0, 0};
        range.includeMin = true;
        return range;
    }
    
    return std::nullopt;
}

bool VersionRange::satisfies(const Version& v) const {
    if (min.has_value()) {
        int cmp = v.compare(*min);
        if (includeMin && cmp < 0) return false;
        if (!includeMin && cmp <= 0) return false;
    }
    
    if (max.has_value()) {
        int cmp = v.compare(*max);
        if (includeMax && cmp > 0) return false;
        if (!includeMax && cmp >= 0) return false;
    }
    
    return true;
}

int SemVer::compare(const Version& a, const Version& b) {
    return a.compare(b);
}

bool SemVer::satisfies(const Version& version, const std::string& rangeStr) {
    auto range = VersionRange::parse(rangeStr);
    if (!range.has_value()) return false;
    return range->satisfies(version);
}

std::vector<Version> SemVer::sortVersions(std::vector<Version> versions) {
    std::sort(versions.begin(), versions.end());
    return versions;
}

std::optional<Version> SemVer::findBestMatch(const std::vector<Version>& available, 
                                             const std::string& range) {
    auto rangeOpt = VersionRange::parse(range);
    if (!rangeOpt.has_value()) return std::nullopt;
    
    std::optional<Version> best;
    for (const auto& v : available) {
        if (rangeOpt->satisfies(v)) {
            if (!best.has_value() || v > *best) {
                best = v;
            }
        }
    }
    
    return best;
}

} // namespace CPMPM
