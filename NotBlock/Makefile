CXX = g++
CXXFLAGS = -std=c++11 -Wall -g

TARGET = TestNotBlock
SRCS = $(wildcard *.cc)
OBJS = $(SRCS:.cc=.o)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cc
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: clean
