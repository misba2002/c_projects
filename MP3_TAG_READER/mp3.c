#include<stdio.h>
#include<string.h>
#include"mp3.h"

// main veiw function


int display_view(MP3 mp3, char *argv[])
{
     if(check_mp3_extension(argv,&mp3)==failure)
     {
        return 0;
     }

     if(open_file(&mp3)==failure)
     {
          return 0;

     }

     if(check_header(&mp3)==failure)
     {
        return 0;
     }

     

     if( Operation_call(&mp3)==failure)
     {
        return 0;
     }

     return 1;
}

// CHECK THE MODE OF THE OPERATION
Operation check_operation(char *argv[])
{
    printf("\n");
    if((strcmp(argv[1],"-e"))==0)
    {
        printf("you have selected edit mode.\n");
        return edit;
    }
    else if((strcmp(argv[1],"-v"))==0)
    {
        printf("you have selected view mode.\n");
        return view;
    }
    else if((strcmp(argv[1],"--help"))==0)
    {
        printf("you have selected help mode.\n");
        return help;
    }
    return unsupported;

}
// CHECK MP3 EXTENSION OF THE 2ND INPUT ARGUMENT
 Status check_mp3_extension(char *argv[],MP3 *mp3)
 {
    char *ext = strrchr(argv[2],'.');

    if(ext==NULL)
    {
        printf("Extenion is empty, please provide proper mp3 extension\n");
        return failure;
    }

    if(strcasecmp(ext,".mp3")!=0)
    {
         printf("Invalid extension, please provide proper mp3 extension\n");
        return failure;
    }
    else if(strcasecmp(ext,".mp3")==0)
    {
       printf("Extension is validated.\n");
       strcpy(mp3->filename, argv[2]);
       printf("filename saved succesfully %s\n",mp3->filename);
       printf("\n");
       
    }
    return success;

    

    
 }
//  OPEN FILE 
Status open_file(MP3 *mp3)
{
    
    mp3->fp = fopen(mp3->filename,"rb");
    if(mp3->fp==NULL)
    {
        perror("File opening failed\n");
        return failure;
    }
    printf("file opened in binary mode\n");
    
    

    return success;
}
// CALCULATE AUSIO OFFSET 
Status audio_offset(MP3 *mp3, char *hed)
{
    printf("\n");
     if((hed[6] | hed[7] | hed[8]| hed[9]) & 0x80)
     {
        printf("Invalid tag size\n");
        return failure;
     }
     else
     {
        mp3->tag_size= ((uint32_t)(hed[6] & 0x7F) << 21) |
                        ((uint32_t)(hed[7] & 0x7F) << 14) |
                        ((uint32_t)(hed[8] & 0x7F) << 7)  |
                        ((uint32_t)(hed[9] & 0x7F) );

         mp3->audio_offset= 10 + mp3->tag_size;
         printf("Tag size is %u\n", mp3->tag_size);
         printf("Audio offset is %u\n", mp3->audio_offset);               
     }
     return success;
}

// CHECK ID3 EXIST OR NOT
Status check_header(MP3 *mp3)
{
    char header[10];

    if(fread(header,1,10,mp3->fp)!=10)
    {
        printf("Unable to read header of the file\n");
        return failure;
    }
    if(header[0]=='I' && header[1]=='D' && header[2]=='3')
    {
         strcpy(mp3->version,"ID3v2");
          printf("%s version found\n", mp3->version);
          if(header[3]!=2 && header[3]!=3)
          {
            printf("Version 4 not suppported\n");
            return failure;
          }
          if(header[3]==3 || header[3]==2)
          {
            mp3->major_version=header[3];
            printf("Major version %d detected\n",mp3->major_version);
          }
        //   SET AUDIO OFFSET
          if(audio_offset(mp3, header)==failure)
          {
            return failure;
          }

        //   CHECK FOR EXTENDED AND COMPRESSED FLAGS
        check_extended_header(mp3,header);
          
          rewind(mp3->fp);
         return success;
    }
   else
   {
        char tag[128];
        if (fseek(mp3->fp, -128, SEEK_END) != 0)
        {
            printf("Unable to seek to the end of file\n");
            return failure;
        }
        if(fread(tag,1,128,mp3->fp)!=128)
        {
          printf("Unable to read TAG at the bottom of the file\n");
          return failure;   
        }
        if (strncmp((char *)tag, "TAG", 3) == 0)
         {
         
         strcpy(mp3->version,"ID3v1");
         printf("%s tag found\n", mp3->version);
         rewind(mp3->fp);
         return success;
        }
        else 
        {
            printf("ID3 not  found\n"); 
            return failure;
        }
   }
    
    
}

// CHECK EXTENDED HEADER PRESENT OR NOT 
void check_extended_header(MP3 *mp3,  char *header)
{
    if (mp3->major_version == 3)
    {
        mp3->extended_flag = 0;

        if (header[5] & 0x40)
        {
            mp3->extended_flag = 1;
        }

        printf("Extended flag = %d\n", mp3->extended_flag);
    }
    else if (mp3->major_version == 2)
    {
        mp3->compressed_flag = 0;

        if (header[5] & 0x40)
        {
            mp3->compressed_flag = 1;
        }

        printf("Compressed flag = %d\n", mp3->compressed_flag);
    }
}
// CALL RESPECTIVE OPERATION FUNCTION

Status  Operation_call(MP3 *mp3)
{
    if (mp3->major_version == 2)
    {
        printf("Processing ID3 major version 2.2\n");
        if(process_v22(mp3)==failure)
        {
            return failure;
        }
        display_metadata(mp3);
        return success;
    }
    else if (mp3->major_version == 3)
    {
        printf("Processing ID3 major version 2.3\n");
        if(process_v23(mp3)==failure)
        {
            return failure;
        }
        display_metadata(mp3);
        return success;
    }
        
}


void  display_help()
{
    printf("For metatag details : ./a.out -v filename.mp3\n");
    printf("For editing         : ./a.out -[tTaAycg] 'value'  <filename.mp3>\n");
    printf("Editing options  -t : Modifies a Title tag\n");
    printf("                 -T : Modifies a Track tag\n");
    printf("                 -a : Modifies an Artist tag\n");
    printf("                 -A : Modifies an Album tag\n");
    printf("                 -y : Modifies a Year tag\n");
    printf("                 -c : Modifies a Comment tag\n");
    printf("                 -g : Modifies an Genre tag\n");
    printf("                 -h : Displays this help info\n");
    printf("                 -v : Prints metadata info\n");
}