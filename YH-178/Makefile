#
# Hui test g++ Makefile on Linux
# Note : it may require to replace front spece characters with <TAB> after you downloaded this Makefile
#

CC=g++
CFLAGS=-c -Wall -g
LDFLAGS = -std=c++17 -lc -lpthread -lev

all: libev_ev_fork_exec libev_pipe_parent_to_child libev_pipe_child_to_parent libev_pipe_child_to_child

libev_ev_fork_exec: libev_ev_fork_exec.o
    $(CC) libev_ev_fork_exec.o $(LDFLAGS) -o libev_ev_fork_exec
libev_ev_fork_exec.o: libev_ev_fork_exec.cpp
    $(CC) $(CFLAGS) libev_ev_fork_exec.cpp $(LDFLAGS) -o libev_ev_fork_exec.o

libev_pipe_parent_to_child: libev_pipe_parent_to_child.o
    $(CC) libev_pipe_parent_to_child.o $(LDFLAGS) -o libev_pipe_parent_to_child
libev_pipe_parent_to_child.o: libev_pipe_parent_to_child.cpp
    $(CC) $(CFLAGS) libev_pipe_parent_to_child.cpp $(LDFLAGS) -o libev_pipe_parent_to_child.o

libev_pipe_child_to_parent: libev_pipe_child_to_parent.o
    $(CC) libev_pipe_child_to_parent.o $(LDFLAGS) -o libev_pipe_child_to_parent
libev_pipe_child_to_parent.o: libev_pipe_child_to_parent.cpp
    $(CC) $(CFLAGS) libev_pipe_child_to_parent.cpp $(LDFLAGS) -o libev_pipe_child_to_parent.o

libev_pipe_child_to_child: libev_pipe_child_to_child.o
    $(CC) libev_pipe_child_to_child.o $(LDFLAGS) -o libev_pipe_child_to_child
libev_pipe_child_to_child.o: libev_pipe_child_to_child.cpp
    $(CC) $(CFLAGS) libev_pipe_child_to_child.cpp $(LDFLAGS) -o libev_pipe_child_to_child.o

clean:
    rm -f *.o libev_ev_fork_exec libev_pipe_parent_to_child libev_pipe_child_to_parent libev_pipe_child_to_child
