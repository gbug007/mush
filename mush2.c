#include "shared.h"
#include <mush.h>

#define PROMPT "8-P "

static void prompt(char *pr);
static void printusage(char *name);
void process_pipeline(pipeline pl);
int check_for_cd(pipeline pl);
void exec_cd(pipeline pl);
void process_input(FILE *input);

int main(int argc, char *argv[]) {
    char *line;
    pipeline pl;
    char *promptstr;
    int done;
    FILE *input;
    
    if (argc > 2) {
        printusage(argv[0]);
        exit(1);
    } else if (argc == 2) {
        if ((input = fopen(argv[1], "r")) == NULL) {
            perror(argv[1]);
            exit(1);
        }

        process_input(input);

        return 0;
    }

    /*set prompt*/
    promptstr = PROMPT;

    done = FALSE;
    prompt(promptstr);

    do {
        if (!(line = readLongString(stdin))) {
            if (feof(stdin)) { /*if you've hit eof*/
                done = TRUE;
            } 
        } else {
            pl = crack_pipeline(line);

            if (pl) { /*process the pipeline*/
                if (!strcmp(pl->stage[0].argv[0], "cd")) { /*there is a cd command*/
                    exec_cd(pl);
                } else {
                    process_pipeline(pl); 
                }
                
                free_pipeline(pl); /*free any alloc'd memory*/

            } else {
                if (clerror == E_EMPTY) {
                    fprintf(stderr, "Invalid null command, line %d.\n", lineno);
                }
            }

            lineno++;
            free(line);
        }

        if (!done) {
            prompt(promptstr);
        }

    } while (!done);
    
    return 0;
}

void process_input(FILE *input) {
    char *line;
    pipeline pl;
    int done;

    done = FALSE;

    do {
        if (!(line = readLongString(input))) {
            if (feof(input)) { /*if you've hit eof*/
                done = TRUE;
            } 
        } else {
            pl = crack_pipeline(line);

            if (pl) { /*process the pipeline*/
                if (!strcmp(pl->stage[0].argv[0], "cd")) { /*there is a cd command*/
                    exec_cd(pl);
                } else {
                    process_pipeline(pl); 
                }
                
                free_pipeline(pl); /*free any alloc'd memory*/

            } else {
                if (clerror == E_EMPTY) {
                    fprintf(stderr, "Invalid null command, line %d.\n", lineno);
                }
            }

            lineno++;
            free(line);
        }

    } while (!done);
}

void prompt(char *pr) {
    if (isatty(STDIN_FILENO) && isatty(STDOUT_FILENO)) {
        printf("%s", pr);
        fflush(stdout);
    }
}

void printusage(char *name) {
    fprintf(stderr, "usage: %s\n", name);
}

void process_pipeline(pipeline pl) {
    int *pipes;
    int num_pipes;
    pid_t *children;
    int i, wstat, io_fd;

    io_fd = 1; /*set to output by default*/
    num_pipes = pl -> length - 1;

    /*allocate space for all pipes*/
    pipes = malloc(PIPE_SIZE * sizeof(int) * num_pipes);
    /*allocate space for all children*/
    children = malloc(sizeof(pid_t) * pl->length);

    for (i = 0; i < pl->length - 1; i++) {
        /*create a pipe between every stage of
        the pipeline*/
        if (pipe(pipes + PIPE_SIZE * i) < 0) {
            perror("pipe");
            exit(42);
        }
    }

    for (i = 0; i < pl->length; i++) {
        
        /*process all the middle processes*/
        if ((children[i] = fork()) == 0) { /*if you're at the i'th child*/
            child_processing(pipes, pl, i, io_fd);
        }
    }

    /*close all pipes*/
    for (i = 0; i < num_pipes; i++) {
        close(pipes[PIPE_SIZE * i + READ_END]);
        close(pipes[PIPE_SIZE * i + WRITE_END]);
    }

    for (i = 0; i < pl->length; i++) {
        if (wait(&wstat) < 0) {
            perror("wait");
        }

        if (WEXITSTATUS(wstat) < 0) {
            perror(pl->stage[i].argv[0]);
        } 
    }

    free(pipes);
    free(children);

}

void exec_cd(pipeline pl) {
    struct passwd *pw;
    char *home;

    if (pl->stage[0].argc == 2) {
        if (chdir(pl->stage[0].argv[1]) < 0) {
            perror("chdir");
        }
    } else if (pl->stage[0].argc == 1) {
        home = getenv("HOME");
        if (home) {
            if (chdir(home) < 0) {
                fprintf(stderr, "unable to determine home directory\n");
            }
        } else {
            pw = getpwuid(getuid());

            if (chdir(pw->pw_dir) < 0) {
                fprintf(stderr, "unable to determine home directory\n");
            }
        }
    } else {
        perror("wrong number of arguments");
    }
}
