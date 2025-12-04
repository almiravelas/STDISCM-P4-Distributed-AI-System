#include "ocr_processor.h"
#include <tesseract/baseapi.h>
#include <leptonica/allheaders.h>
#include <opencv2/opencv.hpp>
#include <mutex>

class OCRProcessor::Impl {
public:
    Impl() {
        if (tess_.Init(nullptr, "eng")) {
            throw std::runtime_error("Could not initialize tesseract");
        }
        tess_.SetPageSegMode(tesseract::PSM_SINGLE_BLOCK);
        tess_.SetVariable("tessedit_do_invert", "0");
    }

    ~Impl() {
        tess_.End();
    }

    std::string processImage(const std::string &imageData) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Convert string to OpenCV Mat
        std::vector<uchar> data(imageData.begin(), imageData.end());
        cv::Mat img = cv::imdecode(data, cv::IMREAD_COLOR);
        if (img.empty()) {
            throw std::runtime_error("Failed to decode image");
        }

        // Preprocess with OpenCV
        cv::Mat gray, binary;
        cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
        cv::adaptiveThreshold(gray, binary, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C, 
                            cv::THRESH_BINARY, 11, 2);

        // Convert to PIX for Tesseract
        PIX* pix = pixCreate(binary.cols, binary.rows, 8);
        for (int y = 0; y < binary.rows; ++y) {
            memcpy(pix->data + y * pix->wpl * 4, binary.ptr(y), binary.cols);
        }

        // Process with Tesseract
        tess_.SetImage(pix);
        char* text = tess_.GetUTF8Text();
        std::string result = text ? text : "";
        delete[] text;
        
        pixDestroy(&pix);
        return result;
    }

private:
    tesseract::TessBaseAPI tess_;
    std::mutex mutex_;
};

OCRProcessor::OCRProcessor() : impl_(std::make_unique<Impl>()) {}
OCRProcessor::~OCRProcessor() = default;

std::string OCRProcessor::processImage(const std::string &imageData) {
    return impl_->processImage(imageData);
}