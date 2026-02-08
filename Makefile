CXX = g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra -pedantic
TARGET = crawler
SRC = main.cpp
INCLUDES = -I./external_rapidjson/include
LIBS = -lcurl

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -f $(TARGET) *.o
