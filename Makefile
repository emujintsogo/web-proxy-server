INCLUDE = -Iinclude
CXX = g++
CXXFLAGS = -Wall -std=c++17 $(INCLUDE)

TARGET = proxy
SRC = src/main.cpp src/ProxyServer.cpp src/HttpParser.cpp
OBJ = $(SRC:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJ)

clean:
	rm -f $(TARGET) $(OBJ)