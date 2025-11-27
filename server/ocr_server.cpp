#include "ocr_server.h"
#include "thread_safe_logger.h"
#include <iostream>
#include <chrono>

// OCRServiceImpl Implementation

OCRServiceImpl::OCRServiceImpl(size_t numThreads)
    : m_stopping(false)
    , m_currentProcessor(0)
{
    auto& logger = ThreadSafeLogger::getInstance();
    
    // Ensure at least one thread
    if (numThreads == 0) {
        numThreads = 1;
    }
    
    logger.printSection("Initializing OCR Service");
    logger.logInfo("Creating " + std::to_string(numThreads) + " OCR processors...");
    
    // Create OCR processors (one per thread for thread safety)
    for (size_t i = 0; i < numThreads; ++i) {
        auto processor = std::make_unique<OCRProcessor>();
        if (processor->isInitialized()) {
            m_processors.push_back(std::move(processor));
        } else {
            logger.logWarning("Failed to initialize processor " + std::to_string(i));
        }
    }
    
    if (m_processors.empty()) {
        logger.logError("Failed to initialize any OCR processors");
        throw std::runtime_error("Failed to initialize any OCR processors");
    }
    
    logger.printSimpleLine("");
    logger.logSuccess("Created " + std::to_string(m_processors.size()) + " OCR processors");
    
    // Start worker threads
    logger.printSection("Starting Worker Threads");
    
    for (size_t i = 0; i < numThreads; ++i) {
        m_workers.emplace_back(&OCRServiceImpl::workerFunction, this, i);
    }
    
    // Small delay to ensure all worker threads start cleanly
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    logger.printSimpleLine("");
    logger.logSuccess("All " + std::to_string(m_workers.size()) + " worker threads started");
}

OCRServiceImpl::~OCRServiceImpl() {
    auto& logger = ThreadSafeLogger::getInstance();
    
    // Signal workers to stop
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_stopping = true;
    }
    m_condition.notify_all();
    
    // Wait for all workers to finish
    for (auto& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    
    logger.logInfo("OCR Service shut down");
}

void OCRServiceImpl::workerFunction(size_t workerId) {
    auto& logger = ThreadSafeLogger::getInstance();
    logger.logSuccess("Worker " + std::to_string(workerId) + " ready");
    
    while (true) {
        std::pair<ocr::ImageRequest, std::function<void(ocr::OCRResponse)>> task;
        
        {
            std::unique_lock<std::mutex> lock(m_queueMutex);
            m_condition.wait(lock, [this] {
                return m_stopping || !m_taskQueue.empty();
            });
            
            if (m_stopping && m_taskQueue.empty()) {
                logger.logInfo("Worker " + std::to_string(workerId) + " shutting down");
                return;
            }
            
            task = std::move(m_taskQueue.front());
            m_taskQueue.pop();
        }
        
        // Process the task
        auto response = processRequest(task.first);
        task.second(response);
    }
}

ocr::OCRResponse OCRServiceImpl::processRequest(const ocr::ImageRequest& request) {
    ocr::OCRResponse response;
    response.set_image_id(request.image_id());
    response.set_filename(request.filename());
    
    // Get a processor (round-robin selection)
    OCRProcessor* processor = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_processorMutex);
        if (!m_processors.empty()) {
            processor = m_processors[m_currentProcessor % m_processors.size()].get();
            m_currentProcessor++;
        }
    }
    
    if (!processor) {
        response.set_success(false);
        response.set_error_message("No OCR processor available");
        return response;
    }
    
    // Convert proto bytes to vector
    const std::string& imageBytes = request.image_data();
    std::vector<unsigned char> imageData(imageBytes.begin(), imageBytes.end());
    
    // Process the image
    auto result = processor->processImage(imageData);
    
    response.set_success(result.success);
    response.set_extracted_text(result.text);
    response.set_error_message(result.errorMessage);
    response.set_confidence(result.confidence);
    
    return response;
}

grpc::Status OCRServiceImpl::ProcessImage(
    [[maybe_unused]] grpc::ServerContext* context,
    const ocr::ImageRequest* request,
    ocr::OCRResponse* response) 
{
    auto& logger = ThreadSafeLogger::getInstance();
    
    logger.logInfo("Received: " + request->filename() + " (ID: " + request->image_id() + ")");
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    *response = processRequest(*request);
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    if (response->success()) {
        logger.logSuccess("Completed: " + request->filename() + 
                         " in " + std::to_string(duration.count()) + "ms" +
                         " (confidence: " + std::to_string(static_cast<int>(response->confidence())) + "%)");
    } else {
        logger.logError("Failed: " + request->filename() + " - " + response->error_message());
    }
    
    return grpc::Status::OK;
}

grpc::Status OCRServiceImpl::ProcessImageStream(
    [[maybe_unused]] grpc::ServerContext* context,
    grpc::ServerReaderWriter<ocr::OCRResponse, ocr::ImageRequest>* stream) 
{
    auto& logger = ThreadSafeLogger::getInstance();
    
    ocr::ImageRequest request;
    std::mutex streamMutex;
    std::atomic<int> pendingTasks(0);
    std::condition_variable cv;
    std::mutex cvMutex;
    
    logger.logInfo("Starting streaming OCR session");
    
    while (stream->Read(&request)) {
        logger.logInfo("Stream received: " + request.filename());
        
        pendingTasks++;
        
        // Create a copy of the request for the async task
        ocr::ImageRequest requestCopy = request;
        
        // Add to task queue
        {
            std::lock_guard<std::mutex> lock(m_queueMutex);
            m_taskQueue.push({requestCopy, [stream, &streamMutex, &pendingTasks, &cv, &logger](ocr::OCRResponse response) {
                {
                    std::lock_guard<std::mutex> lock(streamMutex);
                    stream->Write(response);
                }
                pendingTasks--;
                cv.notify_all();
                
                if (response.success()) {
                    logger.logSuccess("Stream completed: " + response.filename());
                } else {
                    logger.logError("Stream failed: " + response.filename());
                }
            }});
        }
        m_condition.notify_one();
    }
    
    // Wait for all pending tasks to complete
    {
        std::unique_lock<std::mutex> lock(cvMutex);
        cv.wait(lock, [&pendingTasks] { return pendingTasks == 0; });
    }
    
    logger.logSuccess("Streaming OCR session completed");
    
    return grpc::Status::OK;
}

// OCRServer Implementation

OCRServer::OCRServer(const std::string& address, size_t numThreads)
    : m_address(address)
    , m_numThreads(numThreads)
{
}

OCRServer::~OCRServer() {
    shutdown();
}

void OCRServer::run(std::atomic<bool>& shutdownFlag) {
    auto& logger = ThreadSafeLogger::getInstance();
    
    try {
        m_service = std::make_unique<OCRServiceImpl>(m_numThreads);
    } catch (const std::exception& e) {
        logger.logError("Failed to create OCR service: " + std::string(e.what()));
        return;
    }
    
    grpc::ServerBuilder builder;
    
    // Listen on the given address without authentication
    builder.AddListeningPort(m_address, grpc::InsecureServerCredentials());
    
    // Register the service
    builder.RegisterService(m_service.get());
    
    // Build and start the server
    m_server = builder.BuildAndStart();
    
    if (!m_server) {
        logger.logError("Failed to start server on " + m_address);
        return;
    }
    
    logger.printBanner("OCR Server Ready");
    logger.logSuccess("Server listening on " + m_address);
    logger.logSuccess("Worker threads: " + std::to_string(m_numThreads));
    logger.printSimpleLine("");
    logger.logInfo("Press Ctrl+C to shutdown");
    logger.printSimpleLine("");
    
    // Poll for shutdown flag instead of blocking on Wait()
    while (!shutdownFlag) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Shutdown the server gracefully
    shutdown();
}

void OCRServer::shutdown() {
    auto& logger = ThreadSafeLogger::getInstance();
    
    if (m_server) {
        logger.printSimpleLine("");
        logger.logInfo("Shutting down OCR server...");
        m_server->Shutdown();
    }
}