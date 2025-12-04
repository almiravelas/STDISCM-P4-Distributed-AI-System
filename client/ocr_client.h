// ocr_client.h
#ifndef OCR_CLIENT_H
#define OCR_CLIENT_H
#include <future>
#include <grpcpp/grpcpp.h>
#include <QObject>
#include <QString>
#include <QByteArray>
#include <memory>
#include <string>
#include <functional>
#include <vector>
#include <tuple>
#include <mutex>
#include "../generated/ocr_service.grpc.pb.h"

using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using ocr::OCRService;

class OCRClient : public QObject
{
    Q_OBJECT
public:
    explicit OCRClient(const std::string& server_address = "", QObject* parent = nullptr);
    ~OCRClient();

    // Connect to the server
    void connectToServer(const std::string& server_address);

    // Process a single image
    void processImage(const std::string& image_id, 
                     const std::vector<unsigned char>& image_data,
                     const std::string& filename,
                     std::function<void(const ocr::OCRResponse&, bool)> callback);

    // Process a batch of images
    void processBatch(const std::vector<std::tuple<std::string, 
                                                 std::vector<unsigned char>, 
                                                 std::string>>& images,
                     std::function<void(const ocr::OCRResponse&, bool)> callback);

    // Query connection state (DECLARED so cpp definition matches)
    bool isConnected() const;

signals:
    void connectionStatusChanged(bool connected);
    void progressUpdated(int current, int total);
    void resultReady(const QString &imageId, const QString &text, 
                bool success, float confidence,
                const QByteArray &processedImageData = QByteArray());
    void errorOccurred(const QString& message);

private:
    std::unique_ptr<ocr::OCRService::Stub> m_stub;
    std::shared_ptr<grpc::Channel> m_channel;
    bool m_connected;
    mutable std::mutex m_mutex;
    std::vector<std::future<void>> m_futures;
};

#endif // OCR_CLIENT_H
