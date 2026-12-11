In this short video, it will write a inter-process communication example of passing data from one child process to another child process 
using libev and socketpair system call. socketpair does not create traffic on any system network interface—not even on the loopback interface (lo).  
When you call socketpair(2) (typically with AF_UNIX / AF_LOCAL), the operating system kernel creates a pair of connected, unnamed sockets directly in memory. 
Data written to one socket descriptor is buffered in kernel memory and read from the other descriptor without ever passing through a network protocol stack 
(like TCP/IP), routing tables, or a network interface controller (NIC) or virtual loopback device.

Video Link of this example : https://youtu.be/G14fWkVcORI
