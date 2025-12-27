#ifndef CLI_HPP
#define CLI_HPP

#include <string>
#include <vector>
#include <functional>

namespace CPMPM {

enum class CommandType {
    INIT,
    INSTALL,
    ADD,
    REMOVE,
    LIST,
    SEARCH,
    INFO,
    UNKNOWN
};

struct Command {
    CommandType type;
    std::string packageName;
    std::string packageVersion;
    std::string packageUrl;
    std::vector<std::string> args;
};

class CLI {
public:
    static Command parse(int argc, char* argv[]);
    static void printUsage(const std::string& programName);
    static void printError(const std::string& message);
};

} // namespace CPMPM

#endif // CLI_HPP
