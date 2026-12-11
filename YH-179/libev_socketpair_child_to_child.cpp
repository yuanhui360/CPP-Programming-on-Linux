#include <iostream>
#include <stdio.h>
#include <unistd.h>        // Header file for pipe system call
#include <sys/socket.h>    // Header file for socketpair system call
#include <sys/types.h>
#include <sys/wait.h>
#include <sstream>
#include <ev.h>            // libev header file

// Declare fork watchers
ev_fork       fork_watcher;
ev_timer      child_timer_watcher;          // child 1 generate data and write to sv[1]
ev_io         child1_sv_watcher;            // child 1 read from sv[1] and print
ev_io         child2_sv_watcher;            // child 2 read from sv[0] and reply back
ev_child      child1_exit_watcher;
ev_child      child2_exit_watcher;

int  child_timeout_count;

// 1.  Declare socketapir array
int    sv[2];

// ev_fork callback function for fork_watcher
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
    if ( child_timeout_count > 3 ) {
        printf("[Child  PID %d] Timeout reached limit, Stop Child Event Loop\n", getpid());
        close(sv[1]);
        ev_break(EV_A_ EVBREAK_ALL);                // EVBREAK_ONE or EVBREAK_ALL
        return;
    }

    // Generate message data for writing to sv[1]
    // Message format : Timeout callback process (1)
    ss << "Timeout callback process (" << child_timeout_count << ")";
    std::cout << "[Child  PID " << getpid() << "] " << ss.str()
              << " <-- Child 1 write to sv[1]" << std::endl;

    size_t wrt_length = write(sv[1], ss.str().c_str(), ss.str().length());
    if ( wrt_length != ss.str().length() ) {
        printf("[Child  PID %d] ERROR child 1 write to sv[1] \n", getpid());
        ev_break(EV_A_ EVBREAK_ALL);                // EVBREAK_ONE or EVBREAK_ALL
    }

}

// ev_io callback will be trigged when sv reading end is ready for receiving data
static void child_read_cb(struct ev_loop *loop, ev_io *w, int revents)
{
    (void) loop;
    (void) w;
    (void) revents;

    // 1. Declare allocat and reset memory buffer
    char   sv_buf[1024];
    memset(sv_buf, '\0', 1024);

    // 2. Read Data from sv read end, if success print received message
    //    if received EOF or ERROR, stop ev_io watcher and break event loop
    ssize_t n = read(w->fd, sv_buf, sizeof(sv_buf));
    if ( n > 0 ) {
        printf("[Child  PID %d] %s <-- Child 1 recved on sv[1]\n", getpid(), sv_buf);
    } else {
        printf("[Child  PID %d] ev_io sv[1] received EOF or ERROR \n", getpid());
        ev_io_stop(loop, w);
        close(w->fd);
        ev_break(EV_A_ EVBREAK_ALL);
    }
}

static void child_read_reply_cb(struct ev_loop *loop, ev_io *w, int revents)
{
    (void) loop;
    (void) w;
    (void) revents;
    std::stringstream ss;

    // 1. Declare allocat and reset memory buffer
    char   sv_buf[1024];
    memset(sv_buf, '\0', 1024);

    // 2. Read Data from sv read end, if success print received message
    //    if received EOF or ERROR, stop ev_io watcher and break event loop
    ssize_t n = read(w->fd, sv_buf, sizeof(sv_buf));
    if ( n > 0 ) {
        printf("[Child  PID %d] %s <-- Child 2 recved on sv[0]\n", getpid(), sv_buf);
        ss << "child_read_reply_cb() Reply ";
        std::cout << "[Child  PID " << getpid() << "] " << ss.str()
                  << " <-- Child 2 write to sv[0]" << std::endl;
        size_t wrt_length = write(w->fd, ss.str().c_str(), ss.str().length());
        if ( wrt_length != ss.str().length() ) {
            printf("[Child  PID %d] ERROR child_read_reply_cb() write to sv[0]\n", getpid());
            ev_break(EV_A_ EVBREAK_ALL);
        }
    } else {
        printf("[Child  PID %d] ev_io sv[0] received EOF or ERROR \n", getpid());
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
    close(sv[1]);     // Reader end will receive EOF
}

static void child_exit_break_cb(EV_P_ ev_child *w, int revents)
{
    (void) revents;
    ev_child_stop (EV_A_ w);
    close(sv[0]);     // Reader end will receive EOF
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

    // 2.  Create socketpair : 2 endpoint sv[0] and sv[1]
    if ( socketpair(AF_UNIX, SOCK_STREAM, 0, sv)  == -1 ) {
        printf("[Parent PID %d] ERROR Create socketpair()\n", getpid());
        exit(EXIT_FAILURE);
    }
    printf("[Parent PID %d] Create socketpair successfully\n", getpid());

    // 3. Set the default event loop
    struct ev_loop *loop = EV_DEFAULT;

    // 4. Initialize and Start ev_fork and parent ev_timer watcher
    ev_fork_init(&fork_watcher, fork_cb);
    ev_fork_start(loop, &fork_watcher);

    // 5. fork() system call split process into 2, parent and child
    pid_t pid = fork();
    if (pid < 0) {
        printf("[Parent PID %d] ERROR : Fork System Call First Child ...\n", getpid());
        exit(EXIT_FAILURE);
    }
    else if (pid == 0) {
        // ----- Child 1 Process Write to pipe-----
        printf("[Child  PID %d] Child 1 Process - Created Successfully ...\n", getpid());

        //  Notify the event loop that fork occurred
        //  In the child process you must immediately call ev_loop_fork() after a fork()
        ev_loop_fork(loop);

        if ( close(sv[0]) == -1 ) {
            printf("[Child  PID %d] ERROR Close sv[0] unused read/write end.\n", getpid());
            exit(EXIT_FAILURE);
        }
        printf("[Child  PID %d] Close sv[0] unused read/write end Successfully ...\n", getpid());

        //  Initialize and Start child ev_timer watcher
        ev_timer_init(&child_timer_watcher, child_timeout_cb, 4.0, 4.0);
        ev_timer_start(loop, &child_timer_watcher);

        ev_io_init(&child1_sv_watcher, child_read_cb, sv[1], EV_READ);
        ev_io_start(loop, &child1_sv_watcher);

        //  Run the event loop in the child process
        ev_run(loop, 0);

        exit(EXIT_SUCCESS);
    }

    // 6. fork() system call split for second child
    pid_t pid_2 = fork();
    if ( pid_2 < 0 ) {
        printf("[Parent PID %d] ERROR : Fork System Call second child ...\n", getpid());
        exit(EXIT_FAILURE);
    } else if ( pid_2 == 0 ) {
        // ----- Child 2 Process Read from sv[0] -----
        printf("[Child  PID %d] Child 2 Process - Created Successfully ...\n", getpid());

        ev_loop_fork(loop);

        //  Stop unused ev_timer watcher and close unused sv[1] read write end
        ev_timer_stop(loop, &child_timer_watcher);

        if ( close(sv[1]) == -1 ) {
            printf("[Child  PID %d] ERROR Close sv[1] unused read/write end.\n", getpid());
            exit(EXIT_FAILURE);
        }
        printf("[Child  PID %d] Close sv[1] unused read/write end Successfully ...\n", getpid());

        ev_io_init(&child2_sv_watcher, child_read_reply_cb, sv[0], EV_READ);
        ev_io_start(loop, &child2_sv_watcher);

        ev_run(loop, 0);
        exit(EXIT_SUCCESS);
    }

    // ----- Parent Process Continue -----
    std::cout << "[Parent PID " << getpid() << "] Fork() Success - Parent Process Continuing" << std::endl;

    ev_child_init (&child1_exit_watcher, child_exit_cb, pid, 0);
    ev_child_start (loop, &child1_exit_watcher);

    ev_child_init (&child2_exit_watcher, child_exit_break_cb, pid_2, 0);
    ev_child_start (loop, &child2_exit_watcher);

    // 7. Run event loop and handle parent process
    ev_run(loop, 0);

    printf("[Parent PID %d] Program Completed Successfully\n", getpid());
    exit(EXIT_SUCCESS);
}
