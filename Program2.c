#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <dirent.h>
#include <libgen.h>

int main(int argc, char *argv[])
{
    char *args[4];

    args[0] = malloc(100);
    args[1] = malloc(100);
    args[2] = malloc(100);
    args[3] = malloc(100);

    strcpy(args[0], argv[1]);
    strcpy(args[2], argv[2]);

    args[3] = NULL;

    int i = 0;
    while (i < atoi(argv[2]))
    {
        if (fork() != 0)
        {
            sprintf(args[1], "%d", i);
            execv(argv[1], args);
            return 0;
        }
        else
        {
           wait(0);
        }
    i++;
    }
    return 0;    
}