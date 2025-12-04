#ifndef OCR_PROCESSOR_H
#define OCR_PROCESSOR_H

#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include <tesseract/baseapi.h>
#include <leptonica/allheaders.h>
#include <mutex>
#include <memory>

/**
 * @class OCRProcessor
 * @brief Handles OCR processing using Tesseract and OpenCV
 * 
 * This class provides thread-safe OCR processing capabilities
 * using Tesseract for text recognition and OpenCV for image preprocessing.
 */
class OCRProcessor {
public:
    /**
     * @struct OCRResult
     * @brief Contains the result of an OCR operation
     */
    struct OCRResult {
        std::string text;           ///< Extracted text
        bool success;               ///< Whether processing was successful
        std::string errorMessage;   ///< Error message if failed
        float confidence;           ///< Confidence score (0-100)
        std::vector<unsigned char> processedImage;  ///< Processed image data
    };;

    /**
     * @brief Constructs an OCRProcessor instance
     * @param language Language code for Tesseract (default: "eng")
     */
    explicit OCRProcessor(const std::string& language = "eng");
    
    /**
     * @brief Destructor
     */
    ~OCRProcessor();

    /**
     * @brief Processes an image from raw bytes
     * @param imageData Raw image data bytes
     * @return OCRResult containing extracted text or error
     */
    OCRResult processImage(const std::vector<unsigned char>& imageData);
    
    /**
     * @brief Processes an image from a file path
     * @param filePath Path to the image file
     * @return OCRResult containing extracted text or error
     */
    OCRResult processImageFromFile(const std::string& filePath);

    /**
     * @brief Checks if the processor is properly initialized
     * @return true if initialized, false otherwise
     */
    bool isInitialized() const { return m_initialized; }

private:
    /**
     * @brief Preprocesses an image for better OCR results
     * @param input Input image
     * @return Preprocessed image
     */
    cv::Mat preprocessImage(const cv::Mat& input);
    
    /**
     * @brief Performs OCR on a preprocessed image
     * @param image Preprocessed image
     * @return OCRResult
     */
    OCRResult performOCR(const cv::Mat& image);

    std::unique_ptr<tesseract::TessBaseAPI> m_tesseract;
    std::mutex m_mutex;
    bool m_initialized;
    std::string m_language;
};

#endif // OCR_PROCESSOR_H
