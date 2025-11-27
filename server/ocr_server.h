#ifndef OCR_SERVER_H
#define OCR_SERVER_H

#include <grpcpp/grpcpp.h>
#include "ocr_service.grpc.pb.h"
#include "ocr_processor.h"
#include <memory>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>

/**
 * @class OCRServiceImpl
 * @brief gRPC service implementation for OCR processing
 * 
 * Implements the OCRService defined in the proto file with
 * multithreaded processing capabilities.
 */
class OCRServiceImpl final : public ocr::OCRService::Service {
public:
    /**
     * @brief Constructs the OCR service with specified number of worker threads
     * @param numThreads Number of worker threads for processing (default: hardware concurrency)
     */
    explicit OCRServiceImpl(size_t numThreads = std::thread::hardware_concurrency());
    
    /**
     * @brief Destructor - stops all worker threads
     */
    ~OCRServiceImpl();

    /**
     * @brief Processes a single image and returns OCR results
     */
    grpc::Status ProcessImage(grpc::ServerContext* context,
                              const ocr::ImageRequest* request,
                              ocr::OCRResponse* response) override;

    /**
     * @brief Processes a stream of images and returns results as they complete
     */
    grpc::Status ProcessImageStream(
        grpc::ServerContext* context,
        grpc::ServerReaderWriter<ocr::OCRResponse, ocr::ImageRequest>* stream) override;

private:
    /**
     * @brief Worker thread function for processing images
     * @param workerId Unique identifier for this worker thread
     */
    void workerFunction(size_t workerId);
    
    /**
     * @brief Processes a single image request
     * @param request The image request to process
     * @return OCR response with results
     */
    ocr::OCRResponse processRequest(const ocr::ImageRequest& request);

    std::vector<std::unique_ptr<OCRProcessor>> m_processors;
    std::vector<std::thread> m_workers;
    std::queue<std::pair<ocr::ImageRequest, std::function<void(ocr::OCRResponse)>>> m_taskQueue;
    std::mutex m_queueMutex;
    std::condition_variable m_condition;
    std::atomic<bool> m_stopping;
    std::mutex m_processorMutex;
    size_t m_currentProcessor;
};

/**
 * @class OCRServer
 * @brief Main server class that manages the gRPC server lifecycle
 */
class OCRServer {
public:
    /**
     * @brief Constructs the server
     * @param address Server address (e.g., "0.0.0.0:50051")
     * @param numThreads Number of worker threads
     */
    OCRServer(const std::string& address, size_t numThreads = std::thread::hardware_concurrency());
    
    /**
     * @brief Destructor
     */
    ~OCRServer();

    /**
     * @brief Starts the server and blocks until shutdown is requested
     * @param shutdownFlag Atomic flag to check for shutdown requests
     */
    void run(std::atomic<bool>& shutdownFlag);
    
    /**
     * @brief Shuts down the server
     */
    void shutdown();

private:
    std::string m_address;
    std::unique_ptr<grpc::Server> m_server;
    std::unique_ptr<OCRServiceImpl> m_service;
    size_t m_numThreads;
};

#endif // OCR_SERVER_H