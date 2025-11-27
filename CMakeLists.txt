cmake_minimum_required(VERSION 3.16)
project(DistributedOCRSystem VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find required packages
find_package(Qt5 COMPONENTS Core Widgets Network REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Protobuf REQUIRED)
find_package(gRPC CONFIG QUIET)

# If gRPC not found via config, try pkg-config
if(NOT gRPC_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GRPC REQUIRED grpc++ grpc)
endif()

# Find Tesseract
if(WIN32)
    # On Windows with vcpkg, use find_package
    find_package(Tesseract CONFIG)
    if(NOT Tesseract_FOUND)
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(TESSERACT tesseract)
            pkg_check_modules(LEPTONICA lept)
        endif()
    endif()
else()
    # On Linux/Mac, use pkg-config
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(TESSERACT REQUIRED tesseract)
    pkg_check_modules(LEPTONICA REQUIRED lept)
endif()

# Proto generation
set(PROTO_SRC_DIR ${CMAKE_SOURCE_DIR}/proto)
set(PROTO_OUT_DIR ${CMAKE_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${PROTO_OUT_DIR})

# Find protoc and grpc_cpp_plugin
find_program(PROTOC protoc)
find_program(GRPC_CPP_PLUGIN grpc_cpp_plugin)

# Generate proto sources
set(OCR_PROTO ${PROTO_SRC_DIR}/ocr_service.proto)
set(OCR_PROTO_SRCS ${PROTO_OUT_DIR}/ocr_service.pb.cc)
set(OCR_PROTO_HDRS ${PROTO_OUT_DIR}/ocr_service.pb.h)
set(OCR_GRPC_SRCS ${PROTO_OUT_DIR}/ocr_service.grpc.pb.cc)
set(OCR_GRPC_HDRS ${PROTO_OUT_DIR}/ocr_service.grpc.pb.h)

add_custom_command(
    OUTPUT ${OCR_PROTO_SRCS} ${OCR_PROTO_HDRS} ${OCR_GRPC_SRCS} ${OCR_GRPC_HDRS}
    COMMAND ${PROTOC}
    ARGS --grpc_out=${PROTO_OUT_DIR}
         --cpp_out=${PROTO_OUT_DIR}
         --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
         -I${PROTO_SRC_DIR}
         ${OCR_PROTO}
    DEPENDS ${OCR_PROTO}
    COMMENT "Generating gRPC and protobuf sources from ${OCR_PROTO}"
)

# Proto library
add_library(ocr_proto STATIC
    ${OCR_PROTO_SRCS}
    ${OCR_GRPC_SRCS}
)

target_include_directories(ocr_proto PUBLIC ${PROTO_OUT_DIR})
target_link_libraries(ocr_proto PUBLIC
    protobuf::libprotobuf
)

if(gRPC_FOUND)
    target_link_libraries(ocr_proto PUBLIC gRPC::grpc++)
else()
    target_link_libraries(ocr_proto PUBLIC ${GRPC_LIBRARIES})
    target_include_directories(ocr_proto PUBLIC ${GRPC_INCLUDE_DIRS})
endif()

# Add subdirectories
add_subdirectory(server)
add_subdirectory(client)
