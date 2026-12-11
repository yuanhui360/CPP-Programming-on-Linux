#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>

int main() {
    int sv[2];
    char buf[64];

    // Create the bidirectional socket pair
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1) {
        perror("socketpair failed");
        exit(EXIT_FAILURE);
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork failed");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        // Child Process using sv[1]
        close(sv[0]); // Close the endpoint the child won't use

        // Read message from parent
        read(sv[1], buf, sizeof(buf));
        printf("Child received: %s\n", buf);

        // Reply back to parent
        write(sv[1], "Hello Parent!", 13);

        close(sv[1]);
        exit(EXIT_SUCCESS);
    } else {
        // Parent Process using sv[0]
        close(sv[1]); // Close the endpoint the parent won't use

        // Send message to child
        write(sv[0], "Hello Child!", 12);

        // Read reply from child
        read(sv[0], buf, sizeof(buf));
        printf("Parent received: %s\n", buf);

        close(sv[0]);
    }

    return 0;
}
