#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<stdint.h>
#include "mp3.h"


// PROCESS VERION 2.3 OF ID3
 Status process_v23(MP3 *mp3)
 {
    unsigned char size_bytes[4];
    uint32_t ext_size;
    uint32_t remaining;
    long pos;

    // Move to the beginning of the tag body
    if (fseek(mp3->fp, 10, SEEK_SET) != 0)
    {
        return failure;
    }

    if (mp3->extended_flag == 1)
    {
        // Read extended header size
        if (fread(size_bytes, 1, 4, mp3->fp) != 4)
        {
            printf("Unable to read extended header size\n");
            return failure;
        }

        // Convert big-endian bytes into an integer
        ext_size = ((uint32_t)size_bytes[0] << 24) |
                   ((uint32_t)size_bytes[1] << 16) |
                   ((uint32_t)size_bytes[2] << 8)  |
                   (uint32_t)size_bytes[3];

        printf("Extended header size = %u\n", (unsigned int)ext_size);

        // Validate extended header size
        if (ext_size < 6 || ext_size > mp3->tag_size - 4)
        {
            printf("Invalid extended header size\n");
            return failure;
        }

        // Skip remaining extended header bytes
        if (fseek(mp3->fp, (long)ext_size, SEEK_CUR) != 0)
        {
            printf("Unable to skip extended header\n");
            return failure;
        }
    }

    pos=ftell(mp3->fp);

    if (pos < 10 || (uint32_t)(pos - 10) > mp3->tag_size)
    {
        printf("Invalid tag position\n");
        return failure;
    }

    remaining = mp3->tag_size - (uint32_t)(pos - 10);


    printf("Ready to read ID3v2.3 frames\n");

    while(remaining >= 10)
    {
        if (read_frame_23(mp3, &remaining) == failure)
        {
            return failure;
        }

        if (remaining == 0)
        {
            break;
        }
    }

    return success;
 }


// PROCESS VERION 2.2 OF ID3
 Status  process_v22(MP3 *mp3)
 {
     
        uint32_t remaining;
        if(fseek(mp3->fp,10,SEEK_SET)!=0)
        {
            printf("Unable to read header from the fucntion of process v_22\n");
            return failure;
        }
        if(mp3->compressed_flag)
        {
            printf("ID3v2.2 tag is compressed\n");
            printf("Compressed tag processing is not implemented\n");
            return failure;
        }
        printf("Ready to read ID3v2.2 frames\n");

        remaining=mp3->tag_size;

        while (remaining >= 6)
        {
            if (read_frame_22(mp3, &remaining) == failure)
            {
                return failure;
            }
        }
        





       return success;
 }




//  READ FRANE FUCTION FOR VERION 2.3
 Status read_frame_23(MP3 *mp3,  uint32_t *remaining )
 {
   unsigned  char frame_header[10];

   unsigned char frame_id[5];

   unsigned int frame_size;

   int status_flag=0;
   int format_flag=0;

    if(fread(frame_header,1,10,mp3->fp)!=10)
    {
        printf("Error while reading frame header in version 2.3\n");
        return failure;
    }

    memcpy(frame_id,frame_header,4);
    frame_id[4]='\0';

    
    if(frame_header[0]==0)
    {
        *remaining=0;
        return success; //no more frames
    }

    frame_size= ((uint32_t)(frame_header[4])<<24) |
                ((uint32_t)(frame_header[5])<<16) |
                ((uint32_t)(frame_header[6])<<8)  |
                ((uint32_t)(frame_header[7]));
    
 

    status_flag = frame_header[8];
    format_flag = frame_header[9];

    if (*remaining < 10)
    return failure;


    printf("Frame ID: %s\n", frame_id);
    // printf("Frame size: %u\n", (unsigned int)frame_size);
    // printf("Status flag: %02X\n", status_flag);
    // printf("Format flag: %02X\n", format_flag);

     // Check whether frame data fits inside the remaining tag
    if (frame_size > (*remaining-10))
    {
        printf("Invalid frame size\n");
        return failure;
    }

    if (save_frame_data_23(frame_size, frame_id, mp3) == failure)
    {
        printf("Error saving frame data :: read_frame_23\n");
        return failure;
    }

    // Frame data has been consumed
   *remaining -= (10 + frame_size);



    return success;


   

 }
//  SAVE FRAME DATA FROM 2.3 VERION
Status save_frame_data_23(uint32_t frame_size,unsigned char *frame_id,  MP3 *mp3)
{
    unsigned char *frame_data;
    char *dest = NULL;
    uint32_t dest_size = 0;

    if (frame_size < 1)
    {
        return success;
    }

    frame_data = malloc(frame_size + 1);

    if (frame_data == NULL)
    {
        printf("Memory allocation failed\n");
        return failure;
    }

    if (fread(frame_data, 1, frame_size, mp3->fp) != frame_size)
    {
        printf("Error reading frame data\n");
        free(frame_data);
        return failure;
    }

    frame_data[frame_size] = '\0';

    if (strcmp((char *)frame_id, "COMM") == 0)
    {
    Status ret = process_comment(mp3, frame_data, frame_size);

    free(frame_data);

    return ret;
    }

    if (strcmp((char *)frame_id, "TIT2") != 0 &&
                strcmp((char *)frame_id, "TPE1") != 0 &&
                strcmp((char *)frame_id, "TALB") != 0 &&
                strcmp((char *)frame_id, "TYER") != 0 &&
                strcmp((char *)frame_id, "TCON") != 0 &&
                strcmp((char *)frame_id, "TRCK") != 0)
    {
    free(frame_data);
    return success;
    }

    // calculating destination adn destination size
     if (strcmp((char *)frame_id, "TIT2") == 0)
    {
      dest = mp3->title;
      dest_size = sizeof(mp3->title);
    }
    else if(strcmp((char *)frame_id, "TPE1") == 0)
    {
      dest = mp3->artist;
      dest_size = sizeof(mp3->artist);
    }
    else if (strcmp((char *)frame_id, "TALB") == 0)
    {
      dest = mp3->album;
      dest_size = sizeof(mp3->album);
    }  
    else if (strcmp((char *)frame_id, "TYER") == 0)
    {
      dest = mp3->year;
      dest_size = sizeof(mp3->year);
    }    
    else if (strcmp((char *)frame_id, "TCON") == 0)
    {
      dest = mp3->genre;
      dest_size = sizeof(mp3->genre);
    }    
    else if (strcmp((char *)frame_id, "TRCK") == 0)
    {
      dest = mp3->track;
      dest_size = sizeof(mp3->track);
    }
    else
    {
        free(frame_data);
        return success;
    }
    // Currently supporting encoding 0 and 1
    if (frame_data[0] == 0)
    {
        size_t len = strnlen((char *)&frame_data[1], frame_size - 1);
         if (len >= dest_size)
        {
            printf("Metadata is too large for destination buffer\n");
            free(frame_data);
            return failure;
        }

        memcpy(dest, &frame_data[1], len);
        dest[len] = '\0';
      


    }
    else if(frame_data[0]==1)
    {
       if(utf16_to_utf8(&frame_data[1],frame_size-1,dest, dest_size)==failure)
       {
         printf("error while converting uf16 to utf 8\n");
         free(frame_data);
         return failure;
       }


    }
    else
    {
        printf("Unsupported text encoding: %u\n", frame_data[0]);
    }

    

    return success;
}

 //  READ FRANE FUCTION FOR VERION 2.3
 Status read_frame_22(MP3 *mp3, uint32_t *remaining)
 {

    long int pos;
   
    unsigned  char frame_header[6];
    unsigned char frame_id[4];

   unsigned int frame_size;


    

    pos = ftell(mp3->fp);
    printf("Current file pointer position is %ld\n", pos);

    
    printf("reamaining tag header are %u\n",  *remaining);

    //  VERSION 2.2 HAS ATLEAST 6 BYTES OF HEADER
   if(fread(frame_header,1,6,mp3->fp)!=6)
   {
     printf("Error while reading frame header in version 2.3\n");
     
     return failure;
   }

   if(frame_header[0]==0)
   {
    //    PADDING DETECTED NO MORE FRAMES LEFT
    printf("Padding detected\n");
    *remaining=0;
    return success;
   }

    memcpy(frame_id,frame_header,3);
    frame_id[3]='\0';

    frame_size= ((uint32_t)(frame_header[3])<<16) |
                ((uint32_t)(frame_header[4])<<8) |
                ((uint32_t)(frame_header[5])) ;

    if (*remaining < 6)
    return failure;           

    if(frame_size > (*remaining - 6))
    {
        printf("Invalid frame size\n");
    return failure;  
    }

    if(save_frame_data_22(frame_size,frame_id, mp3)==failure)
    {
        printf("Error saving frame data :: read_frame_22\n");
        return failure;

    }
     // Frame data has been consumed
   *remaining -= (6 + frame_size);
    return success;
 
                






 }

 Status save_frame_data_22(uint32_t frame_size, unsigned char *frame_id, MP3 *mp3)
 {
    unsigned char *frame_data;
    char *dest = NULL;
    uint32_t dest_size = 0;


    if(frame_size < 1)
    {
        return success;
    }

    frame_data = malloc((frame_size+1)*sizeof(char));

    if(frame_data==NULL)
    {
        printf("Memory allocation failed\n");
        
        return failure;
    }

    if(fread(frame_data,1,frame_size,mp3->fp)!=frame_size)
    {
        printf("Failed reading frame data from the function :: save_frame_data_22");
        free(frame_data);
        return failure;
    }
    frame_data[frame_size]='\0';

    if (strcmp((char *)frame_id, "COM") == 0)
   {
    Status ret = process_comment(mp3, frame_data, frame_size);

    free(frame_data);

    return ret;
    }


    // calculating destination adn destination size
     if (strcmp((char *)frame_id, "TT2") == 0)
    {
      dest = mp3->title;
      dest_size = sizeof(mp3->title);
    }
    else if(strcmp((char *)frame_id, "TP1") == 0)
    {
      dest = mp3->artist;
      dest_size = sizeof(mp3->artist);
    }
    else if (strcmp((char *)frame_id, "TAL") == 0)
    {
      dest = mp3->album;
      dest_size = sizeof(mp3->album);
    }  
    else if (strcmp((char *)frame_id, "TYE") == 0)
    {
      dest = mp3->year;
      dest_size = sizeof(mp3->year);
    }    
    else if (strcmp((char *)frame_id, "TCO") == 0)
    {
      dest = mp3->genre;
      dest_size = sizeof(mp3->genre);
    }    
    else if (strcmp((char *)frame_id, "TRK") == 0)
    {
      dest = mp3->track;
      dest_size = sizeof(mp3->track);
    }
    else
    {
        free(frame_data);
        return success;
    }
    // Currently supporting encoding 0 and 1
    if (frame_data[0] == 0)
    {
        size_t len = strnlen((char *)&frame_data[1], frame_size - 1);
         if (len >= dest_size)
        {
            printf("Metadata is too large for destination buffer\n");
            free(frame_data);
            return failure;
        }

        memcpy(dest, &frame_data[1], len);
        dest[len] = '\0';
      


    }
    else if(frame_data[0]==1)
    {
       if(utf16_to_utf8(&frame_data[1],frame_size-1,dest, dest_size)==failure)
       {
         printf("error while converting uf16 to utf 8\n");
         free(frame_data);
         return failure;
       }


    }
    else
    {
        printf("Unsupported text encoding: %u\n", frame_data[0]);
    }

    free(frame_data);

    return success;




 }


//  DISPLAY FUNCTION
// void display_metadata(MP3 *mp3)
// {
//     printf("\n------ MP3 DETAILS ------\n");

//     printf("Title       : %s\n", mp3->title);
//     printf("Artist      : %s\n", mp3->artist);
//     printf("Album       : %s\n", mp3->album);
//     printf("Year        : %s\n", mp3->year);
//     printf("Genre       : %s\n", mp3->genre);
//     printf("Track       : %s\n", mp3->track);

//     printf("\n------ COMMENT DETAILS ------\n");

//     printf("Language    : %s\n", mp3->language);
//     printf("Description : %s\n", mp3->description);
//     printf("Comment     : %s\n", mp3->comment);
// }


void display_metadata(MP3 *mp3)
{
    printf("\n");
    printf("================================================\n");
    printf("              MP3 TAG READER\n");
    printf("================================================\n");

    printf("\n");
    printf("  ID3 INFORMATION\n");
    printf("  ----------------------------------------------\n");
    printf("  Tag Version     : %s\n", mp3->version);
    printf("  Major Version   : ID3v2.%d\n", mp3->major_version);
    printf("  Tag Size        : %u bytes\n", mp3->tag_size);
    printf("  Audio Offset    : %u bytes\n", mp3->audio_offset);

    printf("\n");
    printf("  MUSIC METADATA\n");
    printf("  ----------------------------------------------\n");
    printf("  Title           : %s\n",
           mp3->title[0] ? mp3->title : "Not Available");

    printf("  Artist          : %s\n",
           mp3->artist[0] ? mp3->artist : "Not Available");

    printf("  Album           : %s\n",
           mp3->album[0] ? mp3->album : "Not Available");

    printf("  Year            : %s\n",
           mp3->year[0] ? mp3->year : "Not Available");

    printf("  Genre           : %s\n",
           mp3->genre[0] ? mp3->genre : "Not Available");

    printf("  Track           : %s\n",
           mp3->track[0] ? mp3->track : "Not Available");

    printf("\n");
    printf("  COMMENT INFORMATION\n");
    printf("  ----------------------------------------------\n");

    printf("  Language        : %s\n",
           mp3->language[0] ? mp3->language : "Not Available");

    printf("  Description     : %s\n",
           mp3->description[0] ? mp3->description : "Not Available");

    printf("  Comment         : %s\n",
           mp3->comment[0] ? mp3->comment : "Not Available");

    printf("\n");
    printf("================================================\n");
    printf("             END OF MP3 DETAILS\n");
    printf("================================================\n\n");
}
