CXX      := g++
CXXFLAGS := -std=c++17 -Wall -g
TARGET   := select_server
SRCS     := $(wildcard *.cc)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $^

.PHONY: clean
clean:
	rm -f $(TARGET)
