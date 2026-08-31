# Multithreaded HTTP Server

A multithreaded HTTP server implemented in C++ using POSIX socket programming. The server processes HTTP requests over TCP, serves static files, and uses a fixed-size thread pool to handle multiple client connections concurrently.

## Features

- HTTP/1.0 and HTTP/1.1 request handling
- Static file serving
- MIME type detection
- Query-string handling
- HTTP status codes including:
  - 200 OK
  - 400 Bad Request
  - 403 Forbidden
  - 404 Not Found
  - 405 Method Not Allowed
- Basic directory traversal protection
- Reliable TCP response transmission
- Fixed-size worker thread pool
- Thread-safe task queue using mutexes and condition variables
- Concurrent client request processing
- Timestamped request logging
- Graceful server shutdown

## Technologies

- C++20
- POSIX Sockets
- TCP/IP
- HTTP
- C++ Standard Library Threads
- Mutexes and Condition Variables
- Make

## Project Structure

    multithreaded-http-server/
    ├── include/
    │   ├── HttpServer.h
    │   └── ThreadPool.h
    ├── public/
    │   ├── index.html
    │   └── about.html
    ├── src/
    │   ├── HttpServer.cpp
    │   ├── ThreadPool.cpp
    │   └── main.cpp
    ├── Makefile
    ├── .gitignore
    └── README.md

## Building

The project requires a C++20-compatible compiler and a POSIX-compatible environment.

Build the server with:

    make

To remove the compiled executable:

    make clean

## Running

Start the server with:

    ./server

By default, the server listens on:

    http://localhost:8080

Static files are served from the `public/` directory.

## Example Requests

Request the home page:

    curl -i http://localhost:8080/

Request another static resource:

    curl -i http://localhost:8080/about.html

Request a nonexistent resource:

    curl -i http://localhost:8080/missing.html

Test an unsupported HTTP method:

    curl -i -X POST http://localhost:8080/

## Concurrency Testing

Multiple requests can be issued concurrently to test the worker thread pool:

    seq 1 20 | xargs -P 8 -I {} \
    curl -s -o /dev/null -w "%{http_code}\n" \
    http://localhost:8080/

The server distributes client requests across its worker threads rather than creating an unbounded thread for every connection.

## Request Logging

Requests are written to `server.log` with timestamps, request methods, paths, and response statuses.

Example:

    [2026-08-31 14:44:20] GET / -> 200 OK
    [2026-08-31 14:44:24] GET /about.html -> 200 OK
    [2026-08-31 14:44:28] GET /missing.html -> 404 Not Found
    [2026-08-31 14:44:32] POST / -> 405 Method Not Allowed

## Architecture

The application separates HTTP server functionality from concurrency management.

`HttpServer` manages socket creation, connection acceptance, HTTP request processing, static file serving, response generation, and request logging.

`ThreadPool` maintains a fixed collection of worker threads and a synchronized task queue. Incoming client connections are submitted to the pool, where available workers process them concurrently.

This design avoids creating a new thread for every incoming connection while providing concurrent request handling.