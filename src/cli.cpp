#include "cli.hpp"
#include <iostream>
#include <algorithm>

namespace CPMPM {

Command CLI::parse(int argc, char* argv[]) {
    Command cmd;
    cmd.type = CommandType::UNKNOWN;

    if (argc < 2) {
        return cmd;
    }

    std::string cmdName = argv[1];
    std::transform(cmdName.begin(), cmdName.end(), cmdName.begin(), ::tolower);

    if (cmdName == "init") {
        cmd.type = CommandType::INIT;
    } else if (cmdName == "install") {
        cmd.type = CommandType::INSTALL;
    } else if (cmdName == "add") {
        cmd.type = CommandType::ADD;
        if (argc >= 3) cmd.packageName = argv[2];
        if (argc >= 4) cmd.packageVersion = argv[3];
        if (argc >= 5) cmd.packageUrl = argv[4];
    } else if (cmdName == "remove" || cmdName == "rm") {
        cmd.type = CommandType::REMOVE;
        if (argc >= 3) cmd.packageName = argv[2];
    } else if (cmdName == "list" || cmdName == "ls") {
        cmd.type = CommandType::LIST;
    } else if (cmdName == "search") {
        cmd.type = CommandType::SEARCH;
        if (argc >= 3) {
            for (int i = 2; i < argc; ++i) {
                cmd.packageName += std::string(argv[i]) + " ";
            }
            trim(cmd.packageName);
        }
    } else if (cmdName == "info") {
        cmd.type = CommandType::INFO;
        if (argc >= 3) cmd.packageName = argv[2];
        if (argc >= 4) cmd.packageVersion = argv[3];
    }

    return cmd;
}

void CLI::printUsage(const std::string& programName) {
    std::cout << "Usage: " << programName << " <command> [options]\n\n"
              << "Commands:\n"
              << "  init              Initialize new project\n"
              << "  install           Install all dependencies\n"
              << "  add <pkg> <ver> <url>  Add a dependency\n"
              << "  remove <pkg>      Remove a dependency\n"
              << "  list              List installed packages\n"
              << "  search <query>    Search for packages\n"
              << "  info <pkg> [ver]  Show package information\n\n"
              << "Options:\n"
              << "  -h, --help        Show this help\n"
              << "  -v, --version     Show version\n";
}

void CLI::printError(const std::string& message) {
    std::cerr << "Error: " << message << "\n";
}

} // namespace CPMPM
