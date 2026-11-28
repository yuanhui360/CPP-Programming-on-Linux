#include <iostream>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sstream>
#include <ev.h>            // libev header file

// Declare fork watcher and 2 timer watchers
ev_fork       fork_watcher;
ev_io         child_pipe_watcher;
ev_timer      child_timer_watcher;           // Run in child process
ev_child      child_exit_watcher;
ev_child      child2_exit_watcher;

int  child_timeout_count;

// 1.  Declare pipefd array and input buffer
int    pipefd[2];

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

}

// child  ev_timer timeout callback function
static void child_timeout_cb(EV_P_ ev_timer *w, int revents)
{
    (void) w;
    (void) revents;
    std::stringstream ss;

    child_timeout_count++;
    if ( child_timeout_count > 5 ) {
        printf("[Child  PID %d] Timeout reached limit, Stop Child Event Loop\n", getpid());
        close(pipefd[1]);
        ev_break(EV_A_ EVBREAK_ALL);                // EVBREAK_ONE or EVBREAK_ALL
        return;
    }

    ss << "[Child  PID " << getpid() << "] Timeout callback process ("
              << child_timeout_count << ")";
    std::cout << ss.str() << " <-- write to pipe" << std::endl;

    size_t wrt_length = write(pipefd[1], ss.str().c_str(), ss.str().length());
    if ( wrt_length != ss.str().length() ) {
        printf("[Child  PID %d] ERROR write to pipe \n", getpid());
        ev_break(EV_A_ EVBREAK_ALL);                // EVBREAK_ONE or EVBREAK_ALL
    }

}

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
        printf("[Child  PID %d] %s \n", getpid(), pipe_buf);
    } else {
        printf("[Child  PID %d] ev_io pipe received EOF or ERROR \n", getpid());
        ev_io_stop(loop, w);
        close(w->fd);
        ev_break(EV_A_ EVBREAK_ALL);
    }
}

// Create ev_child callback function
static void child_exit_cb(EV_P_ ev_child *w, int revents)
{
    (void) revents;
    ev_child_stop (EV_A_ w);
    printf ("[Child  PID %d] child_exit_cb() process exited with status %x\n", w->rpid, w->rstatus);
    close(pipefd[1]);     // Reader end will receive EOF
}

static void child_exit_break_cb(EV_P_ ev_child *w, int revents)
{
    (void) revents;
    ev_child_stop (EV_A_ w);
    printf ("[Child  PID %d] child_exit_break_cb() process exited with status %x\n", w->rpid, w->rstatus);
    ev_break(EV_A_ EVBREAK_ALL);
}

int main(int argc, char *argv[]) {

    (void) argc;
    // 1. set parent_timeout_count and child_timeout_count to 0
    child_timeout_count = 0;

    if ( argc >= 2 ) {
        printf("Usage   : %s \n", argv[0]);
        printf("Example :\n");
        printf("        : %s \n", argv[0]);
        exit(EXIT_FAILURE);
    }

    std::cout << "[Parent PID " << getpid() << "] Program Starting ("
              << argv[0] << ")" << std::endl;

    // 2.  Create pipe : read_end(pipefd[0]), write_end(pipefd[1])
    if ( pipe(pipefd) == -1 ) {
        printf("[Parent PID %d] ERROR Create pipe()\n", getpid());
        exit(EXIT_FAILURE);
    }

    // 2. Get the default event loop
    struct ev_loop *loop = EV_DEFAULT;

    // 3. Initialize and Start ev_fork and parent ev_timer watcher
    ev_fork_init(&fork_watcher, fork_cb);
    ev_fork_start(loop, &fork_watcher);

    // 4. fork() system call split process into 2, parent and child
    pid_t pid = fork();
    if (pid < 0) {
        printf("[Parent PID %d] ERROR : Fork System Call First Child ...\n", getpid());
        exit(EXIT_FAILURE);
    }
    else if (pid == 0) {
        // ----- Child Process Write to pipe-----
        printf("[Child  PID %d] Child  Process - Created Successfully ...\n", getpid());

        // Add 4. Notify the event loop that fork occurred
        //        In the child process you must immediately call ev_loop_fork() after a fork()
        ev_loop_fork(loop);

        if ( close(pipefd[0]) == -1 ) {
            printf("[Child  PID %d] ERROR Close pipe unused read end.\n", getpid());
            exit(EXIT_FAILURE);
        }
        printf("[Child  PID %d] Close pipe unused read end Successfully ...\n", getpid());

        // Add 5. Initialize and Start child ev_timer watcher
        ev_timer_init(&child_timer_watcher, child_timeout_cb, 4.0, 4.0);
        ev_timer_start(loop, &child_timer_watcher);

        // Add 6. Run the event loop in the child process
        ev_run(loop, 0);

        exit(EXIT_SUCCESS);
    }

    pid_t pid_2 = fork();
    if ( pid_2 < 0 ) {
        printf("[Parent PID %d] ERROR : Fork System Call second child ...\n", getpid());
        exit(EXIT_FAILURE);
    } else if ( pid_2 == 0 ) {
        // ----- Child Process Read from pipe -----
        printf("[Child  PID %d] Child  Process - Created Successfully ...\n", getpid());

        ev_loop_fork(loop);
        ev_timer_stop(loop, &child_timer_watcher);

        if ( close(pipefd[1]) == -1 ) {
            printf("[Child  PID %d] ERROR Close pipe unused write end.\n", getpid());
            exit(EXIT_FAILURE);
        }
        printf("[Child  PID %d] Close pipe unused write end Successfully ...\n", getpid());

        ev_io_init(&child_pipe_watcher, child_read_cb, pipefd[0], EV_READ);
        ev_io_start(loop, &child_pipe_watcher);

        ev_run(loop, 0);
        exit(EXIT_SUCCESS);
    }

    // ----- Parent Process Continue -----
    std::cout << "[Parent PID " << getpid() << "] Fork() Success - Parent Process Continuing" << std::endl;

    ev_child_init (&child_exit_watcher, child_exit_cb, pid, 0);
    ev_child_start (loop, &child_exit_watcher);

    ev_child_init (&child2_exit_watcher, child_exit_break_cb, pid_2, 0);
    ev_child_start (loop, &child2_exit_watcher);

    // Add 7. Run event loop and handle parent process
    ev_run(loop, 0);

    printf("[Parent PID %d] Program Completed Successfully\n", getpid());
    exit(EXIT_SUCCESS);
}
