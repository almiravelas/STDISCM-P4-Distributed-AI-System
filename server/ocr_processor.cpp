#include "ocr_processor.h"
#include "thread_safe_logger.h"
#include <iostream>

OCRProcessor::OCRProcessor(const std::string& language)
    : m_tesseract(std::make_unique<tesseract::TessBaseAPI>())
    , m_initialized(false)
    , m_language(language)
{
    auto& logger = ThreadSafeLogger::getInstance();
    
    // Initialize Tesseract with more detailed configuration
    if (m_tesseract->Init(nullptr, m_language.c_str(), tesseract::OEM_LSTM_ONLY) != 0) {
        logger.logError("Failed to initialize Tesseract with language: " + m_language);
        m_tesseract.reset();
        return;
    }
    
    // Configure Tesseract for better text recognition
    m_tesseract->SetPageSegMode(tesseract::PSM_SINGLE_BLOCK);
    m_tesseract->SetVariable("tessedit_char_whitelist", "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .,!?-()");
    m_tesseract->SetVariable("user_defined_dpi", "300");
    m_tesseract->SetVariable("tessedit_pageseg_mode", "6"); // PSM_SINGLE_BLOCK
    m_tesseract->SetVariable("tessedit_ocr_engine_mode", "1"); // OEM_LSTM_ONLY
    
    m_initialized = true;
    logger.logSuccess("OCR Processor initialized: lang=" + m_language + ", PSM=SINGLE_BLOCK, OEM=LSTM");
}

OCRProcessor::~OCRProcessor() {
    if (m_tesseract) {
        m_tesseract->End();
    }
}

cv::Mat OCRProcessor::preprocessImage(const cv::Mat& input) {
    cv::Mat processed, gray, thresh;
    
    // Convert to grayscale if needed
    if (input.channels() == 3) {
        cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
    } else if (input.channels() == 4) {
        cv::cvtColor(input, gray, cv::COLOR_BGRA2GRAY);
    } else {
        gray = input.clone();
    }
    
    // Apply adaptive histogram equalization
    cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(2.0, cv::Size(8, 8));
    clahe->apply(gray, gray);
    
    // Apply bilateral filter to reduce noise while preserving edges
    cv::bilateralFilter(gray, processed, 9, 75, 75);
    
    // Apply adaptive thresholding with Otsu's method
    cv::threshold(processed, thresh, 0, 255, cv::THRESH_BINARY + cv::THRESH_OTSU);
    
    // Apply dilation to connect text components
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2));
    cv::dilate(thresh, processed, kernel);
    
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
        // Set the image for Tesseract with more detailed error handling
        m_tesseract->SetImage(image.data, image.cols, image.rows, 
                             image.channels(), static_cast<int>(image.step));
        
        // Set a minimum confidence threshold
        m_tesseract->SetVariable("tessedit_min_confidence_pct", "60");
        
        // Get the text with more detailed error handling
        char* outText = m_tesseract->GetUTF8Text();
        if (outText) {
            result.text = std::string(outText);
            
            // Clean up whitespace and newlines
            result.text.erase(std::remove(result.text.begin(), result.text.end(), '\n'), result.text.end());
            result.text = result.text.substr(0, result.text.find_last_not_of(" \n\r\t") + 1);
            
            delete[] outText;
            
            // Get confidence score
            result.confidence = static_cast<float>(m_tesseract->MeanTextConf());
            
            // Check if we got any meaningful text
            if (result.text.empty() || 
                (result.confidence < 60.0f && result.text.length() < 3)) {
                result.success = false;
                result.errorMessage = "No text detected or confidence too low";
            } else {
                result.success = true;
            }
        } else {
            result.errorMessage = "Failed to extract text from image";
        }
        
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