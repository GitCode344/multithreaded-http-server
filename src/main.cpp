#include "HttpServer.h"

#include <csignal>
#include <iostream>

HttpServer* serverInstance = nullptr;

void handleSignal(int signal) {
    if (
        signal == SIGINT &&
        serverInstance != nullptr
    ) {
        serverInstance->stop();
    }
}

int main() {
    const int PORT = 8080;
    const std::size_t WORKER_COUNT = 4;

    HttpServer server(
        PORT,
        WORKER_COUNT
    );

    serverInstance = &server;

    std::signal(
        SIGINT,
        handleSignal
    );

    if (!server.start()) {
        return 1;
    }

    std::cout
        << "\nServer shut down cleanly.\n";

    return 0;
}