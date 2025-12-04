// ocr_client.cpp
#include "ocr_client.h"
#include <grpcpp/grpcpp.h>
#include <QDebug>
#include <QThread>
#include <future>

using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;

OCRClient::OCRClient(const std::string& server_address, QObject* parent)
    : QObject(parent), m_connected(false)
{
    if (!server_address.empty()) {
        connectToServer(server_address);
    }
}

OCRClient::~OCRClient()
{
    // Wait for all async operations to complete
    for (auto& future : m_futures) {
        if (future.valid()) {
            future.wait();
        }
    }
}

void OCRClient::connectToServer(const std::string& server_address)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    
    try {
        // Create channel
        m_channel = grpc::CreateChannel(server_address, 
            grpc::InsecureChannelCredentials());
        
        // Create stub
        m_stub = ocr::OCRService::NewStub(m_channel);
        
        // Test connection
        grpc::ClientContext context;
        ocr::ImageRequest request;
        ocr::OCRResponse response;
        request.set_image_id("test_connection");
        request.set_image_data("");
        request.set_filename("connection_test");
        
        // Set a short timeout for the connection test
        std::chrono::system_clock::time_point deadline = 
            std::chrono::system_clock::now() + std::chrono::seconds(2);
        context.set_deadline(deadline);
        
        Status status = m_stub->ProcessImage(&context, request, &response);
        
        if (status.ok()) {
            m_connected = true;
            QMetaObject::invokeMethod(this, [this]() {
                emit connectionStatusChanged(true);
            });
            qDebug() << "Successfully connected to server";
        } else {
            m_connected = false;
            QMetaObject::invokeMethod(this, [this, status]() {
                emit errorOccurred(QString("Failed to connect to server: %1")
                    .arg(QString::fromStdString(status.error_message())));
            });
        }
    } catch (const std::exception& e) {
        m_connected = false;
        QMetaObject::invokeMethod(this, [this, e]() {
            emit errorOccurred(QString("Connection error: %1").arg(e.what()));
        });
    }
    
    if (!m_connected) {
        QMetaObject::invokeMethod(this, [this]() {
            emit connectionStatusChanged(false);
        });
    }
}

void OCRClient::processImage(const std::string& image_id, 
                           const std::vector<unsigned char>& image_data,
                           const std::string& filename,
                           std::function<void(const ocr::OCRResponse&, bool)> callback)
{
    if (!m_connected) {
        qWarning() << "Not connected to server";
        if (callback) {
            callback(ocr::OCRResponse(), false);
        }
        return;
    }

    m_futures.emplace_back(std::async(std::launch::async, [this, image_id, image_data, filename, callback]() {
    try {
        grpc::ClientContext context;
        ocr::ImageRequest request;
        request.set_image_id(image_id);
        request.set_image_data(image_data.data(), image_data.size());
        request.set_filename(filename);

        ocr::OCRResponse response;
        Status status = m_stub->ProcessImage(&context, request, &response);

        if (status.ok()) {
            QMetaObject::invokeMethod(this, [this, response]() {
                emit resultReady(
                    QString::fromStdString(response.image_id()),
                    QString::fromStdString(response.filename()),
                    QString::fromStdString(response.extracted_text()),
                    response.success(),
                    response.confidence()
                );
            });
            if (callback) {
                callback(response, true);
            }
        } else {
            QMetaObject::invokeMethod(this, [this, status]() {
                emit errorOccurred(QString("RPC failed: %1")
                    .arg(QString::fromStdString(status.error_message())));
            });
            if (callback) {
                callback(ocr::OCRResponse(), false);
            }
        }
    } catch (const std::exception& e) {
        QMetaObject::invokeMethod(this, [this, e]() {
            emit errorOccurred(QString("Error processing image: %1").arg(e.what()));
        });
        if (callback) {
            callback(ocr::OCRResponse(), false);
        }
    }
}));
}

void OCRClient::processBatch(const std::vector<std::tuple<std::string, 
                                                       std::vector<unsigned char>, 
                                                       std::string>>& images,
                           std::function<void(const ocr::OCRResponse&, bool)> callback)
{
    if (!m_connected) {
        qWarning() << "Not connected to server";
        if (callback) {
            callback(ocr::OCRResponse(), false);
        }
        return;
    }

    // Process batch in a separate thread and store the future
    auto future = std::async(std::launch::async, [this, images, callback]() {
        try {
            grpc::ClientContext context;
            auto stream = m_stub->ProcessImageStream(&context);

            bool write_success = true;
            for (const auto& img : images) {
                if (!m_connected) {
                    qWarning() << "Disconnected during batch processing";
                    write_success = false;
                    break;
                }

                const auto& [image_id, image_data, filename] = img;
                ocr::ImageRequest request;
                request.set_image_id(image_id);
                request.set_image_data(image_data.data(), image_data.size());
                request.set_filename(filename);

                if (!stream->Write(request)) {
                    qWarning() << "Broken stream when writing image:" << filename.c_str();
                    write_success = false;
                    break;
                }
            }
            
            stream->WritesDone();
            ocr::OCRResponse response;
            grpc::Status status = stream->Finish();

            if (write_success && status.ok()) {
                QMetaObject::invokeMethod(this, [this]() {
                    emit resultReady("", "Batch Processing", "Batch processing completed", true, 1.0f);
                });
                if (callback) {
                    callback(response, true);
                }
            } else {
                QMetaObject::invokeMethod(this, [this, status]() {
                    emit errorOccurred(QString("Batch processing failed: %1")
                        .arg(QString::fromStdString(status.error_message())));
                });
                if (callback) {
                    callback(ocr::OCRResponse(), false);
                }
            }
        } catch (const std::exception& e) {
            QMetaObject::invokeMethod(this, [this, e]() {
                emit errorOccurred(QString("Error in batch processing: %1").arg(e.what()));
            });
            if (callback) {
                callback(ocr::OCRResponse(), false);
            }
        }
    });
    m_futures.push_back(std::move(future));
}

bool OCRClient::isConnected() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_connected;
}