#include "ocr_processor.h"
#include "thread_safe_logger.h"
#include <iostream>

OCRProcessor::OCRProcessor(const std::string& language)
    : m_tesseract(std::make_unique<tesseract::TessBaseAPI>())
    , m_initialized(false)
    , m_language(language)
{
    auto& logger = ThreadSafeLogger::getInstance();
    
    // Initialize Tesseract
    if (m_tesseract->Init(nullptr, m_language.c_str()) != 0) {
        logger.logError("Failed to initialize Tesseract with language: " + m_language);
        m_tesseract.reset();
        return;
    }
    
    // Set page segmentation mode for better results
    m_tesseract->SetPageSegMode(tesseract::PSM_AUTO);
    
    m_initialized = true;
    logger.logSuccess("OCR Processor initialized: lang=" + m_language + ", PSM=AUTO");
}

OCRProcessor::~OCRProcessor() {
    if (m_tesseract) {
        m_tesseract->End();
    }
}

cv::Mat OCRProcessor::preprocessImage(const cv::Mat& input) {
    cv::Mat processed;
    
    // Convert to grayscale if needed
    if (input.channels() == 3) {
        cv::cvtColor(input, processed, cv::COLOR_BGR2GRAY);
    } else if (input.channels() == 4) {
        cv::cvtColor(input, processed, cv::COLOR_BGRA2GRAY);
    } else {
        processed = input.clone();
    }
    
    // Apply Gaussian blur to reduce noise
    cv::GaussianBlur(processed, processed, cv::Size(3, 3), 0);
    
    // Apply adaptive thresholding for better text detection
    cv::adaptiveThreshold(processed, processed, 255, 
                          cv::ADAPTIVE_THRESH_GAUSSIAN_C, 
                          cv::THRESH_BINARY, 11, 2);
    
    // Optional: Deskew the image (simplified version)
    // More sophisticated deskewing could be implemented if needed
    
    return processed;
}

OCRProcessor::OCRResult OCRProcessor::performOCR(const cv::Mat& image) {
    OCRResult result;
    result.success = false;
    result.confidence = 0.0f;
    
    if (!m_initialized || !m_tesseract) {
        result.errorMessage = "OCR Processor not initialized";
        return result;
    }
    
    try {
        // Set the image for Tesseract
        m_tesseract->SetImage(image.data, image.cols, image.rows, 
                              image.channels(), static_cast<int>(image.step));
        
        // Get the text
        char* outText = m_tesseract->GetUTF8Text();
        if (outText) {
            result.text = std::string(outText);
            delete[] outText;
        }
        
        // Get confidence
        result.confidence = static_cast<float>(m_tesseract->MeanTextConf());
        
        result.success = true;
        
    } catch (const std::exception& e) {
        result.errorMessage = std::string("OCR processing error: ") + e.what();
    }
    
    return result;
}

OCRProcessor::OCRResult OCRProcessor::processImage(const std::vector<unsigned char>& imageData) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    OCRResult result;
    result.success = false;
    result.confidence = 0.0f;
    
    if (imageData.empty()) {
        result.errorMessage = "Empty image data received";
        return result;
    }
    
    try {
        // Decode the image using OpenCV
        cv::Mat image = cv::imdecode(cv::Mat(imageData), cv::IMREAD_COLOR);
        
        if (image.empty()) {
            result.errorMessage = "Failed to decode image data";
            return result;
        }
        
        // Preprocess the image
        cv::Mat preprocessed = preprocessImage(image);
        
        // Perform OCR
        result = performOCR(preprocessed);
        
    } catch (const cv::Exception& e) {
        result.errorMessage = std::string("OpenCV error: ") + e.what();
    } catch (const std::exception& e) {
        result.errorMessage = std::string("Processing error: ") + e.what();
    }
    
    return result;
}

OCRProcessor::OCRResult OCRProcessor::processImageFromFile(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    OCRResult result;
    result.success = false;
    result.confidence = 0.0f;
    
    try {
        // Read the image using OpenCV
        cv::Mat image = cv::imread(filePath, cv::IMREAD_COLOR);
        
        if (image.empty()) {
            result.errorMessage = "Failed to read image file: " + filePath;
            return result;
        }
        
        // Preprocess the image
        cv::Mat preprocessed = preprocessImage(image);
        
        // Perform OCR
        result = performOCR(preprocessed);
        
    } catch (const cv::Exception& e) {
        result.errorMessage = std::string("OpenCV error: ") + e.what();
    } catch (const std::exception& e) {
        result.errorMessage = std::string("Processing error: ") + e.what();
    }
    
    return result;
}