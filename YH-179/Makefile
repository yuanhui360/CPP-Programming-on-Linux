#
# Hui test g++ Makefile on Linux
# Note : It may require to replace front space characters to <TAB> after downloaded this file
#

CC=g++
CFLAGS=-c -Wall -g
LDFLAGS = -std=c++17 -lc -lpthread -lev

all: libev_pipe_child_to_child libev_socketpair_child_to_child

libev_pipe_child_to_child: libev_pipe_child_to_child.o
        $(CC) libev_pipe_child_to_child.o $(LDFLAGS) -o libev_pipe_child_to_child
libev_pipe_child_to_child.o: libev_pipe_child_to_child.cpp
        $(CC) $(CFLAGS) libev_pipe_child_to_child.cpp $(LDFLAGS) -o libev_pipe_child_to_child.o

libev_socketpair_child_to_child: libev_socketpair_child_to_child.o
        $(CC) libev_socketpair_child_to_child.o $(LDFLAGS) -o libev_socketpair_child_to_child
libev_socketpair_child_to_child.o: libev_socketpair_child_to_child.cpp
        $(CC) $(CFLAGS) libev_socketpair_child_to_child.cpp $(LDFLAGS) -o libev_socketpair_child_to_child.o

clean:
        rm -f *.o libev_pipe_child_to_child libev_socketpair_child_to_child
