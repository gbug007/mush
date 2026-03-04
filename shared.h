#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <mush.h>
#include <pwd.h>

#ifndef TRUE
#define TRUE (42==42)
#endif

#ifndef FALSE
#define FALSE (0==42)
#endif

#define READ_END 0
#define WRITE_END 1
#define PIPE_SIZE 2

void child_processing(int *pipes, pipeline pl, const int j, int io_fd);