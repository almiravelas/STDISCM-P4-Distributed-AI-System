# STDISCM-P4-Distributed-AI-System

## Prerequisites

### 1. Install vcpkg (if not already installed)
```powershell
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
```

### 2. Install Required Dependencies
Run these commands in your vcpkg directory:
```powershell
.\vcpkg install grpc:x64-windows
.\vcpkg install protobuf:x64-windows
.\vcpkg install tesseract:x64-windows
.\vcpkg install opencv4:x64-windows
.\vcpkg install qt5-base:x64-windows
.\vcpkg install qt5-widgets:x64-windows
```

**Note:** This will take a while (30-60 minutes depending on your system).

### 3. Set Up CMake Integration
```powershell
.\vcpkg integrate install
```
Copy the CMake toolchain path shown (you'll need it for building).

## Building the Server
```powershell
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build . --config Release
```
## Running the Server
```powershell
$env:TESSDATA_PREFIX="C:\vcpkg\installed\x64-windows\share\tessdata"
.\server\Release\ocr_server.exe
```
The server will start on `localhost:50051` by default.

## Client Guide

### Understanding the gRPC Service

Review `proto/ocr_service.proto` to understand the service interface:
- **ProcessImage**: Send image data and receive OCR text
- **GetServerStatus**: Check if server is ready
- **ProcessBatch**: Process multiple images (streaming)