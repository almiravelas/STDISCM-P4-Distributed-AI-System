#pragma once

#include <string>
#include <memory>

class OCRProcessor {
public:
    OCRProcessor();
    ~OCRProcessor();
    
    std::string processImage(const std::string& imageData);
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};