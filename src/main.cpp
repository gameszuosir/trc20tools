#include <iostream>
#include <string>
#include <csignal>
#include "Dispatcher.hpp"
#include "Address.hpp"
#include "FileLogger.hpp"
#include "MatchRule.hpp"

namespace trc20tools {

static Dispatcher* g_dispatcher = nullptr;

void signalHandler(int signal) {
    if (g_dispatcher) {
        std::cout << "\nStopping..." << std::endl;
        g_dispatcher->stop();
    }
    exit(signal);
}

void printUsage(const char* programName) {
    std::cout << "TRC20 Address Generator (OpenCL GPU when available)\n\n";
    std::cout << "Usage: " << programName << " [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -p, --prefix <prefix>    Address prefix (e.g., T, T1, T12)\n";
    std::cout << "  -s, --suffix <suffix>    Address suffix (e.g., 555555, 888888)\n";
    std::cout << "  -r, --rule <rule>        Match rule (format: prefix:suffix or prefix::pattern)\n";
    std::cout << "                           Examples: T:555555, T1:888888, T1::T12\n";
    std::cout << "  -n, --count <num>        Batch count - generate multiple addresses (default: 1)\n";
    std::cout << "  -t, --threads <num>      GPU global work items hint (default: auto)\n";
    std::cout << "  -d, --device <ID>        OpenCL GPU index (default: 0; see --list-devices)\n";
    std::cout << "  -L, --list-devices       List OpenCL GPU devices and exit\n";
    std::cout << "  -o, --output <file>      Output file for addresses (default: trc20_addresses_<prefix>.txt)\n";
    std::cout << "  -h, --help               Show this help message\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << programName << " -p T\n";
    std::cout << "  " << programName << " -p T -s 555555\n";
    std::cout << "  " << programName << " -p T -s 888888 -n 100\n";
    std::cout << "  " << programName << " -r T1:555555 -n 10\n";
    std::cout << "  " << programName << " -r T1::T12 -n 50\n";
}

} // namespace trc20tools

int main(int argc, char* argv[]) {
    using namespace trc20tools;

    std::string prefix = "T";
    std::string suffix = "";
    std::string ruleStr = "";
    std::string outputFile = "";
    int deviceId = 0;
    int threads = 0;
    size_t batchCount = 1;
    bool listDevices = false;

    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-L" || arg == "--list-devices") {
            listDevices = true;
        } else if (arg == "-p" || arg == "--prefix") {
            if (i + 1 < argc) {
                prefix = argv[++i];
            } else {
                std::cerr << "Error: -p option requires argument" << std::endl;
                return 1;
            }
        } else if (arg == "-d" || arg == "--device") {
            if (i + 1 < argc) {
                deviceId = std::stoi(argv[++i]);
            } else {
                std::cerr << "Error: -d option requires argument" << std::endl;
                return 1;
            }
        } else if (arg == "-t" || arg == "--threads") {
            if (i + 1 < argc) {
                threads = std::stoi(argv[++i]);
            } else {
                std::cerr << "Error: -t option requires argument" << std::endl;
                return 1;
            }
        } else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                outputFile = argv[++i];
            } else {
                std::cerr << "Error: -o option requires argument" << std::endl;
                return 1;
            }
        } else if (arg == "-s" || arg == "--suffix") {
            if (i + 1 < argc) {
                suffix = argv[++i];
            } else {
                std::cerr << "Error: -s option requires argument" << std::endl;
                return 1;
            }
        } else if (arg == "-r" || arg == "--rule") {
            if (i + 1 < argc) {
                ruleStr = argv[++i];
            } else {
                std::cerr << "Error: -r option requires argument" << std::endl;
                return 1;
            }
        } else if (arg == "-n" || arg == "--count") {
            if (i + 1 < argc) {
                batchCount = std::stoull(argv[++i]);
                if (batchCount == 0) {
                    std::cerr << "Error: batch count must be greater than 0" << std::endl;
                    return 1;
                }
            } else {
                std::cerr << "Error: -n option requires argument" << std::endl;
                return 1;
            }
        }
    }

    if (listDevices) {
        int n = Dispatcher::listAcceleratorDevices(std::cout);
        return n < 0 ? 1 : 0;
    }

    // Parse match rule
    MatchRule rule;
    if (!ruleStr.empty()) {
        // Parse rule string (format: prefix:suffix or prefix::pattern)
        size_t colonPos = ruleStr.find(':');
        if (colonPos != std::string::npos) {
            rule.prefix = ruleStr.substr(0, colonPos);
            std::string rest = ruleStr.substr(colonPos + 1);
            
            // Check for double colon (prefix pattern)
            if (rest.find("::") == 0) {
                rule.prefixPattern = rest.substr(2);
                rule.prefixLength = rule.prefixPattern.length();
            } else if (!rest.empty()) {
                rule.suffix = rest;
            }
        } else {
            rule.prefix = ruleStr;
        }
        rule.prefixLength = rule.prefix.length();
        prefix = rule.prefix.empty() ? rule.prefixPattern : rule.prefix;
    } else {
        // Use prefix and suffix
        rule.prefix = prefix;
        rule.suffix = suffix;
        rule.prefixLength = prefix.length();
    }

    // Validate prefix
    if (rule.prefix.empty() && rule.prefixPattern.empty()) {
        std::cerr << "Error: prefix cannot be empty" << std::endl;
        return 1;
    }

    if (!rule.prefix.empty() && rule.prefix[0] != 'T') {
        std::cerr << "Warning: TRC20 addresses usually start with 'T'" << std::endl;
    }

    std::cout << "TRC20 Address Generator" << std::endl;
    std::cout << "======================" << std::endl;
    std::cout << "Match Rule: " << rule.toString() << std::endl;
    std::cout << "Batch Count: " << batchCount << std::endl;
    std::cout << "Device ID: " << deviceId << std::endl;
    std::cout << "Initializing..." << std::endl;

    // Initialize file logger
    std::string logFilename = outputFile.empty() ? ("trc20_addresses_" + prefix + (suffix.empty() ? "" : "_" + suffix) + ".txt") : outputFile;
    if (!FileLogger::initialize(logFilename)) {
        std::cerr << "Warning: Failed to initialize file logger, addresses will not be saved to file" << std::endl;
    } else {
        std::cout << "Log file: " << logFilename << std::endl;
    }

    Dispatcher dispatcher;
    g_dispatcher = &dispatcher;

    // Register signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    if (!dispatcher.init(rule, deviceId, static_cast<size_t>(threads))) {
        std::cerr << "Error: Initialization failed" << std::endl;
        FileLogger::close();
        return 1;
    }

    std::cout << "\nAcceleration: " << dispatcher.accelerationSummary() << "\n" << std::endl;

    std::cout << "Starting address generation..." << std::endl;
    std::cout << "Press Ctrl+C to stop\n" << std::endl;

    // Run generator (batch or single)
    if (batchCount > 1) {
        dispatcher.runBatch(batchCount);
    } else {
        dispatcher.run();
    }

    // Get results
    auto results = dispatcher.getResults();
    if (!results.empty()) {
        std::cout << "\n\nFound " << results.size() << " matching address(es)!" << std::endl;
        std::cout << "========================================\n" << std::endl;
        
        for (size_t i = 0; i < results.size(); i++) {
            const auto& result = results[i];
            std::cout << "Address #" << (i + 1) << ":" << std::endl;
            std::cout << "  Address: " << result.address << std::endl;
            std::cout << "  Private Key: " << result.privateKey << std::endl;
            std::cout << std::endl;
            
            // Log to file
            FileLogger::logAddress(result.address, result.privateKey, rule.toString());
        }
        
        std::cout << "All addresses saved to: " << logFilename << std::endl;
        std::cout << "\nWarning: Keep your private keys safe! Consider using multi-sig addresses!" << std::endl;
    } else {
        std::cout << "\nNo matching address found (stopped)" << std::endl;
    }

    FileLogger::close();
    return 0;
}

