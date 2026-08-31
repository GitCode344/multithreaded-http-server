#include "HttpServer.h"

#include <arpa/inet.h>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

namespace {
std::mutex logMutex;
}

HttpServer::HttpServer(
    int port,
    std::size_t workerCount
)
    : port(port),
      serverSocket(-1),
      running(false),
      threadPool(workerCount) {
}

bool HttpServer::start() {
    serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (serverSocket < 0) {
        std::cerr << "Failed to create socket.\n";
        return false;
    }

    int option = 1;

    if (setsockopt(
            serverSocket,
            SOL_SOCKET,
            SO_REUSEADDR,
            &option,
            sizeof(option)) < 0) {

        std::cerr << "Failed to set socket options.\n";

        close(serverSocket);
        serverSocket = -1;

        return false;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(port);

    if (bind(
            serverSocket,
            reinterpret_cast<sockaddr*>(&serverAddress),
            sizeof(serverAddress)) < 0) {

        std::cerr << "Failed to bind socket.\n";

        close(serverSocket);
        serverSocket = -1;

        return false;
    }

    if (listen(serverSocket, 10) < 0) {
        std::cerr << "Failed to listen on socket.\n";

        close(serverSocket);
        serverSocket = -1;

        return false;
    }

    running = true;

    std::cout
        << "Server listening on http://localhost:"
        << port
        << '\n';

    while (running) {
        sockaddr_in clientAddress{};

        socklen_t clientAddressLength =
            sizeof(clientAddress);

        int clientSocket = accept(
            serverSocket,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressLength
        );

        if (clientSocket < 0) {
            if (!running) {
                break;
            }

            std::cerr
                << "Failed to accept client connection.\n";

            continue;
        }

        threadPool.enqueue(
            [this, clientSocket]() {
                handleClient(clientSocket);
            }
        );
    }

    return true;
}

void HttpServer::stop() {
    running = false;

    if (serverSocket >= 0) {
        close(serverSocket);
        serverSocket = -1;
    }
}

void HttpServer::handleClient(int clientSocket) {
    char buffer[4096] = {0};

    ssize_t bytesReceived = recv(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0
    );

    if (bytesReceived <= 0) {
        close(clientSocket);
        return;
    }

    std::string request(
        buffer,
        bytesReceived
    );

    std::istringstream requestStream(request);

    std::string method;
    std::string path;
    std::string version;

    if (!(requestStream >> method >> path >> version)) {
        sendResponse(
            clientSocket,
            "400 Bad Request",
            "text/plain",
            "400 Bad Request\n"
        );

        logRequest(
            "UNKNOWN",
            "UNKNOWN",
            "400 Bad Request"
        );

        close(clientSocket);
        return;
    }

    std::cout
        << "Worker "
        << std::this_thread::get_id()
        << " | "
        << method
        << " "
        << path
        << " | "
        << version
        << '\n';

    if (
        version != "HTTP/1.1" &&
        version != "HTTP/1.0"
    ) {
        sendResponse(
            clientSocket,
            "400 Bad Request",
            "text/plain",
            "400 Bad Request\n"
        );

        logRequest(
            method,
            path,
            "400 Bad Request"
        );

        close(clientSocket);
        return;
    }

    if (method != "GET") {
        sendResponse(
            clientSocket,
            "405 Method Not Allowed",
            "text/plain",
            "405 Method Not Allowed\n"
        );

        logRequest(
            method,
            path,
            "405 Method Not Allowed"
        );

        close(clientSocket);
        return;
    }

    std::string originalPath = path;

    if (path == "/") {
        path = "/index.html";
    }

    if (path.find("..") != std::string::npos) {
        sendResponse(
            clientSocket,
            "403 Forbidden",
            "text/plain",
            "403 Forbidden\n"
        );

        logRequest(
            method,
            originalPath,
            "403 Forbidden"
        );

        close(clientSocket);
        return;
    }

    std::size_t queryPosition =
        path.find('?');

    if (queryPosition != std::string::npos) {
        path = path.substr(
            0,
            queryPosition
        );
    }

    std::string filePath =
        "public" + path;

    std::ifstream file(
        filePath,
        std::ios::binary
    );

    if (!file) {
        sendResponse(
            clientSocket,
            "404 Not Found",
            "text/plain",
            "404 Not Found\n"
        );

        logRequest(
            method,
            originalPath,
            "404 Not Found"
        );

        close(clientSocket);
        return;
    }

    std::ostringstream fileBuffer;
    fileBuffer << file.rdbuf();

    std::string body =
        fileBuffer.str();

    sendResponse(
        clientSocket,
        "200 OK",
        getContentType(filePath),
        body
    );

    logRequest(
        method,
        originalPath,
        "200 OK"
    );

    close(clientSocket);
}

std::string HttpServer::getContentType(
    const std::string& path
) const {
    if (path.ends_with(".html")) {
        return "text/html";
    }

    if (path.ends_with(".css")) {
        return "text/css";
    }

    if (path.ends_with(".js")) {
        return "application/javascript";
    }

    if (path.ends_with(".json")) {
        return "application/json";
    }

    if (path.ends_with(".png")) {
        return "image/png";
    }

    if (
        path.ends_with(".jpg") ||
        path.ends_with(".jpeg")
    ) {
        return "image/jpeg";
    }

    if (path.ends_with(".gif")) {
        return "image/gif";
    }

    if (path.ends_with(".svg")) {
        return "image/svg+xml";
    }

    if (path.ends_with(".txt")) {
        return "text/plain";
    }

    if (path.ends_with(".ico")) {
        return "image/x-icon";
    }

    return "application/octet-stream";
}

bool HttpServer::sendAll(
    int clientSocket,
    const std::string& data
) const {
    std::size_t totalSent = 0;

    while (totalSent < data.size()) {
        ssize_t bytesSent = send(
            clientSocket,
            data.data() + totalSent,
            data.size() - totalSent,
            0
        );

        if (bytesSent <= 0) {
            return false;
        }

        totalSent += static_cast<std::size_t>(
            bytesSent
        );
    }

    return true;
}

void HttpServer::sendResponse(
    int clientSocket,
    const std::string& status,
    const std::string& contentType,
    const std::string& body
) const {
    std::ostringstream response;

    response
        << "HTTP/1.1 "
        << status
        << "\r\n"
        << "Content-Type: "
        << contentType
        << "\r\n"
        << "Content-Length: "
        << body.size()
        << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;

    if (!sendAll(
            clientSocket,
            response.str()
        )) {
        std::cerr
            << "Failed to send complete response.\n";
    }
}

void HttpServer::logRequest(
    const std::string& method,
    const std::string& path,
    const std::string& status
) {
    std::lock_guard<std::mutex> lock(logMutex);

    std::ofstream logFile(
        "server.log",
        std::ios::app
    );

    if (!logFile) {
        std::cerr
            << "Failed to open server.log\n";

        return;
    }

    std::time_t now =
        std::time(nullptr);

    char timestamp[64];

    std::strftime(
        timestamp,
        sizeof(timestamp),
        "%Y-%m-%d %H:%M:%S",
        std::localtime(&now)
    );

    logFile
        << "["
        << timestamp
        << "] "
        << method
        << " "
        << path
        << " -> "
        << status
        << '\n';
}