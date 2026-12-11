#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<ctype.h>
#include"lexical.h"



char *keywords[]={"if","else","for","while","do","switch","case","default","sizeof","goto","return","continue","break",NULL};

char *keyword_datype[]={"const","volatile","extern","auto","register","static","signed","unsigned","short","long","double","char","int","float","struct","union","enum","void","typedef",NULL};

char operators[]={'/', '+', '-', '*', '%', '=', '<', '>','~', '!', '^', '?', '&', '|', ',' , '.' ,  ':' , '0'};

char *triple_operator[]={"<<=",">>=",NULL};

char *double_operator[]={"&&","||","==","<<",">>","!=","<=", ">=" , "++",  "--" , "+=",  "-="  ,"*=" , "/=",  "%=",  "&=" , "|=" ,"->" ,"^=",NULL};



char open_bracket[]={'(','{','[','\0'};
 
char close_bracket[]={')','}',']','\0'};



  char word[200];
  int word_index;
  long int token_size;

Status is_el(char ch)
{
    if(ch==';')
    {
        return success;
    }
    else return failure;
}

Status check_keywords(char word[])
{
   for(int i=0; keywords[i]!=NULL; i++)
   {
      if(strcmp(keywords[i],word)==0)
      {
        return success;
      }
   }
   return failure;

}

Status check_data_keywords(char word[])
{
   for(int i=0; keyword_datype[i]!=NULL; i++)
   {
      if(strcmp(keyword_datype[i],word)==0)
      {
        return success;
      }
   }
   return failure;

}

Status check_operator(char ch)
{
    for(int i=0; (operators[i]!='0'); i++)
    {
        if(operators[i]==ch)
        {
            return success;
        }
    }
    return failure;
}
Status check_double_operator(char *word)
{
    for(int i=0;double_operator[i]!=NULL; i++)
   {
      if(strcmp(double_operator[i],word)==0)
      {
        return success;
      }
   }
   return failure;

}

Status check_triple_operator(char *word)
{
    for(int i=0;triple_operator[i]!=NULL; i++)
   {
      if(strcmp(triple_operator[i],word)==0)
      {
        return success;
      }
   }
   return failure;

}

Status  check_open_bracket(char ch)
{
     for(int i=0; (open_bracket[i]!='\0'); i++)
    {
        if(open_bracket[i]==ch)
        {
            return success;
        }
    }
    return failure;
     
}

Status check_close_bracket(char ch)
{
    for(int i=0; close_bracket[i]!='\0'; i++)
    {
        if(close_bracket[i]==ch)
        {
            return success;
        }
    }
    return failure;
}



 Status check_extension(char *argv)
 {
    char *ext = strrchr(argv,'.');
    if(ext == NULL)
    {
        printf("Invalid input file extension doesn't exit please provide proper .c extension\n");
        return failure;
    }

    if(strcmp(ext,".c")==0)
    {
        printf(".c extension exist\n");
        return success;

    }
    else
    {
         printf("Invalid input file extension,please provide proper .c extension\n");
         return failure;
    }

 }

 Status save_open_file(char *name,sc_file  *ptr)
 {
    ptr->fp = fopen(name,"r");

    if(ptr->fp==NULL)
    {
        printf("%s file doesn't exist\n",name);
        return failure;
    }

    printf("file save succesfully\n");
    return success;

 }

  Status get_file_size(sc_file *ptr)
  {
    if(fseek(ptr->fp,0,SEEK_END)!=0)
    {
        printf("couldn't fo until end of the file\n");
        return failure;
    }
    
    ptr->file_size = ftell(ptr->fp);
    printf("Estimated file size is %lu\n", ptr->file_size);
    rewind(ptr->fp);
    printf("Currently file offset is %lu\n", ftell(ptr->fp));
    return success;

  }

  Status generate_tokens(sc_file *ptr,Token **token)
  {
    printf("\n");
      int ch;
       while((ch = get_char(ptr))!=EOF)
       {
        // printf("CHARACTER = %c ASCII = %d\n", ch, ch);
            if(ishash((char)ch))
            {
                 while(ch!=EOF && ch!='\n')
                {
                    word[word_index++]= (char)ch;
                    ch = get_char(ptr);
                }
                word[word_index++]='\0';
               
                if(add_token(token, "Preproccesor directive")==failure)
                {
                    printf("Error in saving token\n");
                    return failure;
                }
                printf("TYPE : %s           TOKEN : %s\n",
                (*token)[token_size-1].type,
                (*token)[token_size-1].token);
        
                word_index=0;

                
                
                
            }
            else if((uc)ch=='_' || isalpha((uc)ch))
            { 
                 
                while(ch == '_' || isalnum((uc)ch))
                {
                    word[word_index++] = ch;
                    ch = get_char(ptr);
                }
                 word[word_index++]='\0';
                   if(ch != EOF)
                    {
                         if(fseek(ptr->fp, -1, SEEK_CUR)!=0)
                            {
                                printf("failed moving file pointer back in check isalpha condition");
                                return failure;
                            }
                    }

                  if(check_data_keywords(word)==success)
                 {
                     if(add_token(token, "Type Keyword")==failure)
                    {
                       printf("Error in saving token\n");
                       return failure;
                    } 
                     
                     
                 }
                 else if(check_keywords(word)==success)
                 {
                      if(add_token(token, "Control Keyword")==failure)
                    {
                       printf("Error in saving token\n");
                       return failure;
                    } 

                 }
                 else
                 {

                 
                    if(add_token(token, "Identifier")==failure)
                    {
                        printf("Error in saving token\n");
                        return failure;
                    }
                }    
                printf("TYPE : %s           TOKEN : %s\n",
                (*token)[token_size-1].type,
                (*token)[token_size-1].token);
        
                word_index=0; 
            }
            else if(is_el((uc)ch)==success)
            {
                 word[0] = ch;
                word[1] = '\0';
                word_index = 0;

                if(add_token(token, "END-LINE") == failure)
                    return failure;

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);


            }
            else if (ch == '/')
            {
                word[word_index++] = '/';
                int count=0;
                ch = get_char(ptr);
                count++;
                 
                if(ch == '/')
                {
                   
                   
                    while(ch!=EOF && ch !='\n')
                    {
                        
                      word[word_index++] = ch;
                      ch = get_char(ptr);
                      count++;
                        
                    }
                    word[word_index] = '\0';
                    word_index=0;
                    if(add_token(token, "Single_line_comment") == failure)
                            return failure;

                    printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);

                    

                }
                else if(ch == '*')
                {
                    while(ch!=EOF)
                    {
                        
                      word[word_index++] = ch;
                      ch = get_char(ptr);
                      count++;
                      if(ch=='*')
                      {
                        break;
                      }
                        
                    }
                    ch = get_char(ptr);
                    count++;
                    if(ch!=EOF && ch=='/')
                    {
                        word[word_index++]='*';
                        word[word_index++]='/';

                    word[word_index] = '\0';
                    word_index=0;
                    if(add_token(token, "multi_line_comment") == failure)
                            return failure;

                    printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);

                    }
                   

                }
               else
                {
                    word_index = 0;
                    word[0] = '/';

                    if(ch == '=')
                    {
                        word[1] = '=';
                        word[2] = '\0';

                        if(add_token(token, "DOUBLE_OPERATOR") == failure)
                            return failure;
                    }
                    else
                    {
                        word[1] = '\0';

                        if(ch != EOF)
                        {
                            ungetc(ch, ptr->fp);
                        }

                        if(add_token(token, "OPERATOR") == failure)
                            return failure;
                    }

                    printf("TYPE : %s           TOKEN : %s\n",
                        (*token)[token_size-1].type,
                        (*token)[token_size-1].token);
                }

            }
            else if(check_operator((char)ch) == success)
            {
                int next_char = get_char(ptr);
                int third_char = EOF;

                word[0] = ch;
                word[1] = '\0';

                if(next_char != EOF)
                {
                    word[1] = next_char;
                    word[2] = '\0';

                    third_char = get_char(ptr);

                    if(third_char != EOF)
                    {
                        word[2] = third_char;
                        word[3] = '\0';
                    }
                }

                // CHECK TRIPLE OPERATOR
                if(check_triple_operator(word) == success)
                {
                    if(add_token(token, "TRIPLE_OPERATOR") == failure)
                        return failure;
                }

                // CHECK DOUBLE OPERATOR
                else
                {
                    if(third_char != EOF)
                    {
                         if(fseek(ptr->fp, -1, SEEK_CUR)!=0)
                            {
                                printf("failed moving file pointer back in check operator condition");
                                return failure;
                            }
                    }

                    word[2] = '\0';

                    if(check_double_operator(word) == success)
                    {
                        if(add_token(token, "DOUBLE_OPERATOR") == failure)
                            return failure;
                    }

                    // CHECK SINGLE OPERATOR
                    else
                    {
                        if(next_char != EOF)
                        {
                            if(fseek(ptr->fp, -1, SEEK_CUR)!=0)
                            {
                                printf("failed moving file pointer back in check operator condition");
                                return failure;
                            }

                        }

                        word[1] = '\0';

                        if(add_token(token, "OPERATOR") == failure)
                            return failure;
                    }
                }

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);
            }
            else if(check_close_bracket((uc)ch)==success)
            {
                  word[0] = ch;
                word[1] = '\0';
                word_index = 0;

                if(add_token(token, "CLOSE_BRACKET") == failure)
                    return failure;

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);

            }
            else if(check_open_bracket((uc)ch)==success)
            {
                word[0] = ch;
                word[1] = '\0';
                word_index = 0;

                if(add_token(token, "OPEN_BRACKET") == failure)
                    return failure;

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);

            }
            else if(isdigit(ch))
            {

                while(ch!=EOF && (isdigit(ch) || ch=='.'))
                {
                    word[word_index++]=ch;
                    ch = get_char(ptr);
                }

                 if(ch != EOF)
                {
                    if(fseek(ptr->fp, -1, SEEK_CUR)!=0)
                    {
                        printf("failed moving file pointer back in check dgit condition");
                        return failure;
                    }
                }


                  word[word_index++]='\0';
                  word_index=0;

                char *first_dot = strchr(word,'.');
                char *second_dot = strrchr(word,'.');
                if(first_dot!=NULL && second_dot!=NULL && first_dot==second_dot)
                {
                   if(add_token(token, "FLOATING_CONST") == failure)
                    return failure;

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token);   
                }
                else
                {
                      if(add_token(token, "NUMERIC_CONST") == failure)
                    return failure;

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token); 

                }

              

            }
            else if(ch=='"')
            {
                int escape=0;
                while(ch!=EOF)
                {
                    word[word_index++]=ch;
                    ch = get_char(ptr);
                    

                    if(ch=='"' && escape==0 )
                    {
                        word[word_index++]=ch;
                        word[word_index++]='\0';
                        word_index=0;
                        break;
                    }
                    if(ch=='\\' && escape==0)
                    {
                        escape=1;
                    }
                    else{ escape=0;}
                    
                }
                 if(add_token(token, "STRING_LITERAL") == failure)
                    return failure;

                printf("TYPE : %s           TOKEN : %s\n",
                    (*token)[token_size-1].type,
                    (*token)[token_size-1].token); 
                
            }
            else if(ch == 39)
            {
                word[word_index++]=ch;
                int ch = get_char(ptr);
                if(isalnum(ch))
                {
                    word[word_index++]=ch;
                    ch = get_char(ptr);
                    if(ch==39)
                    {
                                word[word_index++]=39;
                                word[word_index++]='\0';
                                word_index=0;
                            if(add_token(token, "CHARACTER_CONSTANT") == failure)
                            return failure;

                        printf("TYPE : %s           TOKEN : %s\n",
                            (*token)[token_size-1].type,
                            (*token)[token_size-1].token);    
                    }
                }
                else
                {
                    if(fseek(ptr->fp,-3,SEEK_CUR)!=0)
                    {
                        printf("failed moving pointer back to  3 position ic check ascii value 39\n");
                        return failure;
                    }
                }
            }
            


            
           
       }
       return success;
       
  }

  Status tokens_init(Token **tokens)
  {
        *tokens = malloc(sizeof(**tokens));
        if(*tokens == NULL)
        {
            return failure;
        }
        else
        {
            printf("Memory allocated for tokens\n");
            return success;
        } 

  }

  Status increase_token_size(Token **token)
  {
    Token *temp = realloc(*token,(token_size+1) * sizeof(**token));
    if(temp==NULL)
    {
        printf("Reallocation failed\n");
        return failure;
    }
    else
    {
        *token = temp;
    } 
    return success;
  }

  Status add_token(Token **token, char *type)
  {
    if(increase_token_size(token)==failure)
    {
    printf("Token saving failed\n");
    return failure;
    }
    strcpy((*token)[token_size].token, word);
    strcpy((*token)[token_size].type, type);
   
    token_size++;
    word_index=0;
    return success;

  }


  int get_char(sc_file *ptr)
  {
    return fgetc(ptr->fp);

  }
  int ishash(char ch)
  {
    return ch=='#';
  }



