#include <iostream>
#include <stdio.h>
#include <unistd.h>        // Header file for pipe system call
#include <sys/types.h>
#include <sys/wait.h>
#include <sstream>
#include <ev.h>            // libev header file

// Declare fork watcher and 2 timer watchers
// CHG 1. Remove 2 timer watchers and 2 timeout count variables
//        Add a new ev_io watcher
ev_fork       fork_watcher;
ev_io         child_pipe_watcher;

// ev_fork callback function of fork_watcher
static void fork_cb(struct ev_loop *loop, ev_fork *w, int revents)
{
    (void) loop;
    (void) w;
    (void) revents;
    std::stringstream ss;

    // print log info that fork callback function has been invoked
    ss << "[Child  PID " << getpid() << "] ev_fork callback triggered from ev_loop_fork()" << std::endl;
    std::cout << ss.str();

    // Add perform application-specific child re-initializatione here
    // CHG 2. Remove ev_timer_stop() in fork_cb()
}

// parent ev_timer timeout callback function
// child  ev_timer timeout callback function
// CHG 3. Remove 2 timeout callback functions
//        Create ev_io callback function for reading pipe in child process
static void child_read_cb(struct ev_loop *loop, ev_io *w, int revents)
{
    (void) loop;
    (void) w;
    (void) revents;

    // 1. Declare allocat and reset memory buffer
    char   pipe_buf[1024];
    memset(pipe_buf, '\0', 1024);

    // 2. Read Data from pipe read end, if success print received message
    //    if received EOF or ERROR, stop ev_io watcher and break event loop
    ssize_t n = read(w->fd, pipe_buf, sizeof(pipe_buf));
    if ( n > 0 ) {
        printf("Child  PID %d] %s \n", getpid(), pipe_buf);
    } else {
        printf("[Child  PID %d] ev_io pipe received EOF or ERROR \n", getpid());
        ev_io_stop(loop, w);
        close(w->fd);
        ev_break(EV_A_ EVBREAK_ALL);
    }
}

int main(int argc, char *argv[]) {

    (void) argc;
    // Add 1. set parent_timeout_count and child_timeout_count to 0
    // CHG 4. Remove set timeout count variables to 0
    //        Declare pipefd array and input buffer
    int    pipefd[2];
    char   input_buf[1024];
    memset(input_buf, '\0', 1024);

    // CHG 5. Adjust usage, no command line argument
    if ( argc >= 2 ) {
        printf("Usage   : %s \n", argv[0]);
        printf("Example :\n");
        printf("        : %s \n", argv[0]);
        exit(EXIT_FAILURE);
    }

    std::cout << "[Parent PID " << getpid() << "] Program Starting ("
              << argv[0] << ")" << std::endl;

    // CHG 6. Create pipe : read_end(pipefd[0]), write_end(pipefd[1])
    if ( pipe(pipefd) == -1 ) {
        printf("[Parent PID %d] ERROR Create pipe()\n", getpid());
        exit(EXIT_FAILURE);
    }

    // Add 2. Get the default event loop
    struct ev_loop *loop = EV_DEFAULT;

    // Add 3. Initialize and Start ev_fork and parent ev_timer watcher
    ev_fork_init(&fork_watcher, fork_cb);
    ev_fork_start(loop, &fork_watcher);

    // CHG 7. Remove Initialize and Start parent ev_timer watcher
    //        Add set ignore SIGPIPE signal
    signal(SIGPIPE, SIG_IGN);

    // fork() system call split process into 2, parent and child
    pid_t pid = fork();
    if (pid < 0) {
        printf("[Parent PID %d] Fork System Call Failed.\n", getpid());
        exit(EXIT_FAILURE);
    }
    else if (pid == 0) {
        // ----- Child Process -----
        printf("[Child  PID %d] Child Process - Created Successfully (%s)\n", getpid(), argv[1]);

        // CHG 8. Close unused pipe write end
        if ( close(pipefd[1]) == -1 ) {
            printf("[Child  PID %d] ERROR Close pipe write end Failed.\n", getpid());
            exit(EXIT_FAILURE);
        }

        // Add 4. Notify the event loop that fork occurred
        //        In the child process you must immediately call ev_loop_fork() after a fork()
        ev_loop_fork(loop);

        // Add 5. Initialize and Start child ev_timer watcher
        // CHG 9. Remove Initialize and Start ev_timer watcher
        //        Add Initialize and Start ev_io watcher
        ev_io_init(&child_pipe_watcher, child_read_cb, pipefd[0], EV_READ);
        ev_io_start(loop, &child_pipe_watcher);

        // Add 6. Run the event loop in the child process
        ev_run(loop, 0);

        // CHG 10. Remove exec() call

        exit(EXIT_SUCCESS);
    }
    else {
        // ----- Parent Process Continue -----
        std::cout << "[Parent PID " << getpid() << "] Split Success - Parent Process Continuing" << std::endl;

        // CHG 11. Close unused pipe read end
        if ( close(pipefd[0]) == -1 ) {
            printf("[Parent PID %d] ERROR Close unused pipe read end.\n", getpid());
            exit(EXIT_FAILURE);
        }

        // CHG 12. Loop get message from console and write to pipe write end
        for ( ;; ) {
            memset(input_buf, '\0', 1024);
            std::cin.getline(input_buf, 1024);
            int msg_length = strlen(input_buf);
            if ( msg_length == 0 ) {
                break;
            }

            std::cout << "Parent PID " << getpid() << "] " << input_buf << std::endl;
            int wrt_length = write(pipefd[1], input_buf, msg_length);
            if ( wrt_length != msg_length ) {
                printf("[Parent PID %d] ERROR write data to pipe write end.\n", getpid());
                exit(EXIT_FAILURE);
            }
        }

        // CHG 13. exit from for() loop, close the pipe write end
        //         reader end will receive EOF
        std::cout << "[Parent PID " << getpid() << "] Close pipe write end pipefd[1]" << std::endl;
        close(pipefd[1]);

        pid_t c_pid = wait(NULL); // Wait for the child to finish executing
        printf("[Parent PID %d] Child Process (%d) has finished executing.\n", getpid(), c_pid);

        // Add 7. Run event loop and handle parent process
        // CHG 14. Remove run event loop in parent process
        // ev_run(loop, 0);
    }

    printf("[Parent PID %d] Program Completed Successfully\n", getpid());
    exit(EXIT_SUCCESS);
}
