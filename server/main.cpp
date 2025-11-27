#include "ocr_server.h"
#include "thread_safe_logger.h"
#include <iostream>
#include <csignal>
#include <cstdlib>
#include <atomic>

// Global flag for signal handling
static std::atomic<bool> g_shutdown_requested(false);

/**
 * @brief Signal handler for graceful shutdown
 */
void signalHandler(int signum) {
    auto& logger = ThreadSafeLogger::getInstance();
    logger.logWarning("Received signal " + std::to_string(signum) + ", shutting down...");
    g_shutdown_requested = true;
}

/**
 * @brief Print usage information
 */
void printUsage(const char* programName) {
    auto& logger = ThreadSafeLogger::getInstance();
    logger.printSimpleLine("Usage: " + std::string(programName) + " [OPTIONS]");
    logger.printSimpleLine("");
    logger.printSimpleLine("Options:");
    logger.printSimpleLine("  -p, --port PORT      Port to listen on (default: 50051)");
    logger.printSimpleLine("  -a, --address ADDR   Address to bind to (default: 0.0.0.0)");
    logger.printSimpleLine("  -t, --threads NUM    Number of worker threads (default: hardware concurrency)");
    logger.printSimpleLine("  -h, --help           Show this help message");
    logger.printSimpleLine("");
}

int main(int argc, char* argv[]) {
    auto& logger = ThreadSafeLogger::getInstance();
    
    std::string address = "0.0.0.0";
    int port = 50051;
    size_t numThreads = std::thread::hardware_concurrency();
    
    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if ((arg == "-p" || arg == "--port") && i + 1 < argc) {
            port = std::atoi(argv[++i]);
            if (port <= 0 || port > 65535) {
                logger.logError("Invalid port number");
                return 1;
            }
        } else if ((arg == "-a" || arg == "--address") && i + 1 < argc) {
            address = argv[++i];
        } else if ((arg == "-t" || arg == "--threads") && i + 1 < argc) {
            int threads = std::atoi(argv[++i]);
            if (threads <= 0) {
                logger.logError("Invalid number of threads");
                return 1;
            }
            numThreads = static_cast<size_t>(threads);
        } else {
            logger.logError("Unknown option: " + arg);
            printUsage(argv[0]);
            return 1;
        }
    }
    
    // Construct server address
    std::string serverAddress = address + ":" + std::to_string(port);
    
    logger.printBanner("OCR Server Initialization");
    logger.logInfo("Server Address: " + serverAddress);
    logger.logInfo("Worker Threads: " + std::to_string(numThreads));
    logger.printSimpleLine("");
    
    // Create server
    OCRServer server(serverAddress, numThreads);
    
    // Set up signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // Run the server (this will block until shutdown)
    server.run(g_shutdown_requested);
    
    logger.printSimpleLine("");
    logger.logSuccess("Server stopped gracefully");
    return 0;
}