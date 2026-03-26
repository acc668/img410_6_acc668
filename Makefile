CC = g++
CFLAGS = -Wall -Wextra -std=c++11 -O2
LDFLAGS = -lm

TARGET = raycast
SRCS = raycast.cpp texture.cpp
OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CC) $(CFLAGS) -c -o $@ $<

raycast.o: raycast.cpp raycast.hpp texture.hpp
texture.o: texture.cpp texture.hpp

clean:
	rm -f $(OBJS) $(TARGET)