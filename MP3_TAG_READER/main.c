
#include <stdio.h>
#include <string.h>
#include "mp3.h"

int main(int argc, char *argv[])
{
    MP3 mp3;
    // Help operation
    if (argc == 2 &&
        (strcmp(argv[1], "--help") == 0 ||
         strcmp(argv[1], "-h") == 0))
    {
        display_help();
        return 0;
    }

    // Minimum argument validation
    if (argc < 3)
    {
        printf("Incorrect format of command line arguments\n");
        printf("Info: use ./a.out --help for help menu\n");
        return 0;
    }

    Operation res = check_operation(argv);

    // VIEW MODE
    if (res == view)
    {
        if (argc != 3)
        {
            printf("Usage: ./a.out -v filename.mp3\n");
            return 0;
        }

        if (display_view(mp3, argv) == 0)
        {
            return 0;
        }

        printf("\n=====Display : DONE======\n");
    }

    // EDIT MODE
    else if (res == edit)
    {
        if (argc != 5)
        {
            printf("Incorrect edit command format\n");
            printf("Usage: ./a.out -e -t 'value' filename.mp3\n");
            return 0;
        }

        if (edit_mp3(argv[2], argv[3], argv[4]) == failure)
        {
            printf("\n=====EDIT : FAILED=====\n");
            return 0;
        }

        printf("\n=====EDIT : DONE=====\n");
    }

    // HELP MODE
    else if (res == help)
    {
        display_help();
    }

    // INVALID OPERATION
    else
    {
        printf("Invalid operation\n");
        printf("Use ./a.out --help for help menu\n");
    }

    return 0;
}
