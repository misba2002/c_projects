#ifndef LEX_H
#define LEX_H
typedef unsigned char uc;
typedef enum
{
    success,
    failure
}Status;

typedef struct
{
    FILE *fp;
    char filename[100];
    unsigned long int file_size;
}sc_file;

typedef struct
{
    char token[100];
    char type[100];
}Token;

extern char *keywords[];
extern char *keyword_datype[];

extern char operators[];
extern char symbols[];

extern  char word[200];
extern  int word_index;
extern  long int token_size;

 Status check_extension(char *argv);

 Status save_open_file(char *name,sc_file  *ptr);

 Status generate_tokens(sc_file *ptr, Token **tokens);

 Status get_file_size(sc_file *ptr);

 Status tokens_init(Token **tokens);

  Status increase_token_size(Token **token);

 Status add_token(Token **token, char *type);

int get_char(sc_file *ptr);

int ishash(char ch);

Status  check_symbols(char ch);

Status check_operator(char ch);

Status check_data_keywords(char word[]);

Status check_keywords(char word[]);

Status check_close_bracket(char ch);

Status check_open_bracket(char ch);




#endif