@echo off
setlocal

set PROTO_PATH=proto
set CPP_OUT_DIR=generated

if not exist %CPP_OUT_DIR% mkdir %CPP_OUT_DIR%

protoc -I=%PROTO_PATH% --cpp_out=%CPP_OUT_DIR% --grpc_out=%CPP_OUT_DIR% --plugin=protoc-gen-grpc=grpc_cpp_plugin.exe %PROTO_PATH%/ocr_service.proto

echo Done generating gRPC code.