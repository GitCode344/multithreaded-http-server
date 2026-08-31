#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "ThreadPool.h"

#include <atomic>
#include <string>

class HttpServer {
public:
    HttpServer(int port, std::size_t workerCount);

    bool start();
    void stop();

private:
    void handleClient(int clientSocket);

    std::string getContentType(const std::string& path) const;

    bool sendAll(
        int clientSocket,
        const std::string& data
    ) const;

    void sendResponse(
        int clientSocket,
        const std::string& status,
        const std::string& contentType,
        const std::string& body
    ) const;

    void logRequest(
        const std::string& method,
        const std::string& path,
        const std::string& status
    );

    int port;
    int serverSocket;

    std::atomic<bool> running;

    ThreadPool threadPool;
};

#endif