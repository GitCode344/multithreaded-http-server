CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pthread -Iinclude

SRC = src/main.cpp src/HttpServer.cpp src/ThreadPool.cpp
TARGET = server

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: clean