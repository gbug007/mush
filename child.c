#include "shared.h"
#include <mush.h>

void child_processing(int *pipes, pipeline pl, const int j, int io_fd) {
    int i, num_pipes;

    if (j == 0) { /*if you're the first child in the pipe*/
        /*connect STDOUT to write end of the first pipe*/
        if (dup2(pipes[0 + WRITE_END], STDOUT_FILENO) < 0) {
            perror("dup2");
            exit(-1);
        }

    } else if (j == pl->length - 1) { /*if you're the last child*/
        /*connect STDIN to the read end of the last pipe*/
        if (dup2(pipes[PIPE_SIZE * (j - 1) + READ_END], STDIN_FILENO) < 0) {
            perror("dup2");
            exit(-1);
        }

    } else { /*if you're any other child*/
        /*connect STDIN to the read end of the previous pipe*/
        if (dup2(pipes[PIPE_SIZE * (j - 1) + READ_END], STDIN_FILENO) < 0) {
            perror("dup2");
            exit(-1);
        }

        /*connect STDOUT to the write end of the j'th pipe*/
        if (dup2(pipes[PIPE_SIZE * j + WRITE_END], STDOUT_FILENO) < 0) {
            perror("dup2");
            exit(-1);
        }

    }

    num_pipes = pl -> length - 1;
    /*close all pipes*/
    for (i = 0; i < num_pipes; i++) {
        close(pipes[PIPE_SIZE * i + READ_END]);
        close(pipes[PIPE_SIZE * i + WRITE_END]);
    }

    if (pl->stage[j].outname) { /*if output is non-null*/
        /*write to a file, truncating if it exists, and duplicate
        the STDOUT file no to it*/
        if ((io_fd = open(pl->stage[j].outname, 
        O_WRONLY | O_CREAT | O_TRUNC, 
        S_IRWXU | S_IRWXG | S_IRWXO)) < 0) {
            perror(pl->stage[j].outname);
            exit(1);
        }

        if (dup2(io_fd, STDOUT_FILENO) < 0) {
            perror("dup2");
            exit(-1);
        }

    } else if (pl->stage[j].inname) { /*if input is non-null*/
        /*read from a file, duplicating the STDIN file no to it*/
        if ((io_fd = open(pl->stage[j].inname, O_RDONLY)) < 0) {
            perror(pl->stage[j].inname);
            exit(1);
        }

        if (dup2(io_fd, STDIN_FILENO) < 0) {
            perror("dup2");
            exit(-1);
        }
    }

    /*execute program*/
    execvp(pl->stage[j].argv[0], pl->stage[j].argv);
    perror(pl->stage[j].argv[0]);
    exit(1);
}
