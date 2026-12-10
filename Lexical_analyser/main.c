#include<stdio.h>
#include"lexical.h"
#include<stdlib.h>
int main(int argc, char *argv[])
{
    sc_file  source;
    Token token;
    Token *tokens;
    if(tokens_init(&tokens)==failure)
    {
        return failure;

    }
    


    if(argc < 2)
    {
        printf("File name absent please include .c file\n");
        return 0;
    }

    if(check_extension(argv[1])==failure)
    {
          return 0;
    }

    if(save_open_file(argv[1],&source)==failure)
    {
        return 0;
    }

    if(get_file_size(&source)==failure)
    {
        return 0;
    }

    if(generate_tokens(&source, &tokens)==failure)
    {
        return 0;
    }

    free(tokens);

    

    

}