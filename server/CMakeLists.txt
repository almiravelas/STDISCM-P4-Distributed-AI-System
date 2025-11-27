add_executable(ocr_server
    main.cpp
    ocr_server.cpp
    ocr_server.h
    ocr_processor.cpp
    ocr_processor.h
)

target_include_directories(ocr_server PRIVATE
    ${TESSERACT_INCLUDE_DIRS}
    ${LEPTONICA_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
)

if(Tesseract_FOUND)
    # Using vcpkg's Tesseract
    target_link_libraries(ocr_server PRIVATE
        ocr_proto
        Tesseract::libtesseract
        ${OpenCV_LIBS}
    )
else()
    # Using pkg-config's Tesseract
    target_link_libraries(ocr_server PRIVATE
        ocr_proto
        ${TESSERACT_LIBRARIES}
        ${LEPTONICA_LIBRARIES}
        ${OpenCV_LIBS}
        pthread
    )
endif()

if(gRPC_FOUND)
    target_link_libraries(ocr_server PRIVATE gRPC::grpc++)
else()
    target_link_libraries(ocr_server PRIVATE ${GRPC_LIBRARIES})
    target_include_directories(ocr_server PRIVATE ${GRPC_INCLUDE_DIRS})
endif()
