@echo off
setlocal

set PROTO_PATH=proto
set CPP_OUT_DIR=generated

:: Try to find protoc in common locations
set PROTOC_PATH=
if exist "C:\vcpkg\installed\x64-windows\tools\protobuf\protoc.exe" (
    set PROTOC_PATH=C:\vcpkg\installed\x64-windows\tools\protobuf\protoc.exe
    set GRPC_PLUGIN=C:\vcpkg\installed\x64-windows\tools\grpc\grpc_cpp_plugin.exe
) else if exist "C:\Program Files\protoc\bin\protoc.exe" (
    set "PROTOC_PATH=C:\Program Files\protoc\bin\protoc.exe"
    set "GRPC_PLUGIN=C:\Program Files\grpc\bin\grpc_cpp_plugin.exe"
) else (
    echo Error: Could not find protoc in any known location.
    echo Please install Protocol Buffers and make sure it's in your PATH.
    exit /b 1
)

if not exist %CPP_OUT_DIR% mkdir %CPP_OUT_DIR%

echo Using protoc from: %PROTOC_PATH%
echo Using grpc_plugin from: %GRPC_PLUGIN%

"%PROTOC_PATH%" -I=%PROTO_PATH% --cpp_out=%CPP_OUT_DIR% --grpc_out=%CPP_OUT_DIR% --plugin=protoc-gen-grpc="%GRPC_PLUGIN%" %PROTO_PATH%/ocr_service.proto

if %ERRORLEVEL% NEQ 0 (
    echo Failed to generate protobuf files.
    exit /b 1
)

echo Successfully generated gRPC code.