# =========================================================
# client/CMakeLists.txt
# =========================================================

cmake_minimum_required(VERSION 3.16)

project(ocr_client LANGUAGES CXX)

# Set output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOMOC_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
set(CMAKE_AUTOUIC_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# Proto sources (from parent CMakeLists)
set(CLIENT_SOURCES
    main.cpp
    mainwindow.cpp
    ocr_client.cpp
    imageitemwidget.cpp
    ${PROTO_SRCS}
    ${PROTO_GRPC_SRCS}
)

# UI file
set(UI_FILE "${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.ui")
if(NOT EXISTS ${UI_FILE})
    message(FATAL_ERROR "UI file not found: ${UI_FILE}")
endif()
qt5_wrap_ui(CLIENT_FORMS_HEADERS ${UI_FILE})
list(APPEND CLIENT_SOURCES ${UI_FILE})

# Resource files
qt5_add_resources(CLIENT_RESOURCES resources.qrc)

# Create executable
add_executable(ocr_client
    ${CLIENT_SOURCES}
    ${CLIENT_FORMS_HEADERS}
    ${CLIENT_RESOURCES}
)

# ------------------------
# Find packages
# ------------------------
find_package(Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(OpenCV REQUIRED)

# Use pkg-config to find Tesseract and Leptonica (more reliable with vcpkg)
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(TESSERACT IMPORTED_TARGET tesseract)
    pkg_check_modules(LEPTONICA IMPORTED_TARGET lept)
endif()

# Fallback to manual find if pkg-config doesn't work
if(NOT TESSERACT_FOUND)
    find_package(Tesseract CONFIG)
    if(NOT Tesseract_FOUND)
        # Manual search as last resort
        find_path(TESSERACT_INCLUDE_DIR tesseract/baseapi.h
            PATHS ${CMAKE_PREFIX_PATH}/include
        )
        find_library(TESSERACT_LIBRARY 
            NAMES tesseract tesseract50 tesseract51 tesseract52 tesseract53 tesseract54 tesseract55
            PATHS ${CMAKE_PREFIX_PATH}/lib
        )
        if(TESSERACT_INCLUDE_DIR AND TESSERACT_LIBRARY)
            set(TESSERACT_FOUND TRUE)
            set(TESSERACT_INCLUDE_DIRS ${TESSERACT_INCLUDE_DIR})
            set(TESSERACT_LIBRARIES ${TESSERACT_LIBRARY})
        endif()
    endif()
endif()

if(NOT LEPTONICA_FOUND)
    find_package(Leptonica CONFIG)
    if(NOT Leptonica_FOUND)
        find_path(LEPTONICA_INCLUDE_DIR leptonica/allheaders.h
            PATHS ${CMAKE_PREFIX_PATH}/include
        )
        find_library(LEPTONICA_LIBRARY 
            NAMES leptonica lept
            PATHS ${CMAKE_PREFIX_PATH}/lib
        )
        if(LEPTONICA_INCLUDE_DIR AND LEPTONICA_LIBRARY)
            set(LEPTONICA_FOUND TRUE)
            set(LEPTONICA_INCLUDE_DIRS ${LEPTONICA_INCLUDE_DIR})
            set(LEPTONICA_LIBRARIES ${LEPTONICA_LIBRARY})
        endif()
    endif()
endif()

# Verify we found the required libraries
if(NOT TESSERACT_FOUND)
    message(FATAL_ERROR "Tesseract not found! Install with: vcpkg install tesseract:x64-windows")
endif()
if(NOT LEPTONICA_FOUND)
    message(FATAL_ERROR "Leptonica not found! Install with: vcpkg install leptonica:x64-windows")
endif()

# ------------------------
# Include directories
# ------------------------
target_include_directories(ocr_client PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}   # For generated UI headers
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROTO_INCLUDE_DIRS}         # Protobuf includes
    ${OpenCV_INCLUDE_DIRS}
    ${TESSERACT_INCLUDE_DIRS}
    ${LEPTONICA_INCLUDE_DIRS}
)

# Set target properties
target_include_directories(ocr_client PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_BINARY_DIR}/generated
)

target_link_libraries(ocr_client PRIVATE
    Qt5::Widgets
    Qt5::Network
    ocr_proto
    ${OpenCV_LIBS}
)

# Link Tesseract and Leptonica using different methods depending on what was found
if(TARGET PkgConfig::TESSERACT)
    target_link_libraries(ocr_client PRIVATE PkgConfig::TESSERACT)
elseif(TARGET Tesseract::libtesseract)
    target_link_libraries(ocr_client PRIVATE Tesseract::libtesseract)
else()
    target_link_libraries(ocr_client PRIVATE ${TESSERACT_LIBRARIES})
endif()

if(TARGET PkgConfig::LEPTONICA)
    target_link_libraries(ocr_client PRIVATE PkgConfig::LEPTONICA)
elseif(TARGET Leptonica::leptonica)
    target_link_libraries(ocr_client PRIVATE Leptonica::leptonica)
else()
    target_link_libraries(ocr_client PRIVATE ${LEPTONICA_LIBRARIES})
endif()

# ------------------------
# Copy DLLs on Windows after build
# ------------------------
if(WIN32)
    add_custom_command(TARGET ocr_client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:ocr_client>
            $<TARGET_FILE_DIR:ocr_client>
        COMMAND_EXPAND_LISTS
    )
endif()