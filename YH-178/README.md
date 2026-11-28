In this example, we are going to build a practical C++ program that combines libev with Linux pipes system call to 
perform inter-process communication (IPC) between parent process and child process after fork().
pipe() system call creates a unidirectional data channel used for inter-process communication. it has two distinct 
ends—the write end and the read end. Data written into pipe write end pipefd[1] travels through the kernel buffer and pulled from 
pipefd[0] on the read end.
A critical rule to remember is that a pipe is strictly a unidirectional data channel.  A single pipe can only handle 
communication in one direction: either parent-to-child, child-to-parent or child-to-child, but never be both ways simultaneously. 
If your application architecture requires full-duplex, two-way communication, the standard pattern is to create two separate 
pipes—one dedicated to parent-to-child traffic, and a second one for child-to-parent or child-to-child traffic.

Video link for this example : https://youtu.be/y1176Udi7A0
