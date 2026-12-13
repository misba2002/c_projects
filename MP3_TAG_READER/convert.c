#include<stdio.h>
#include<string.h>
#include<stdint.h>
#include"mp3.h"

Status utf16_to_utf8(unsigned char *src,uint32_t src_size,char *dest,uint32_t dest_size)
{
    uint32_t i = 2;     //SOURCE index started at 2 to skip bom characters
    uint32_t j = 0;     //destination index
    uint16_t wc;           //unit code for 2bytes
    uint16_t wc2;          //unit code for saroogate pairs
    uint32_t codepoint;   //actual unicode character value
    int little_endian;    //flag for BOM DATA

    // VALIDATE
    if(src==NULL || dest==NULL || src_size < 2 || dest_size==0)
    {
        return failure;
    }

    // cheking little endian or big endian data
    if(src[0]==0xff && src[1]==0xfe)
    {
        little_endian=1;
    }
    else if(src[0]== 0xFE && src[1]==0xff)
    {
        little_endian=0;
    }
    else 
    {
        printf("BOM validation failed the data is not lE not BE\n");
        return failure;
    }

    // cheking evenness of the src size after removing byte order BOM
    if((src_size-2)%2!=0)
    {
        printf("invalid UTF16  data\n ");
        return failure;
    }

    // calculate unitcode
    while(i < src_size)
    {
        if(little_endian)
        {
        wc =  src[i] | ((uint32_t)src[i+1] << 8);
        }
        else
        {
            wc = ((uint32_t)src[i]<<8) | src[i+1];
        }

        i+=2;

        if(wc==0)
        {
            printf("null character detected in the data\n");
            break;
        }

        if (wc >= 0xD800 && wc <= 0xDBFF)//cheking fro high surrogate
        {
            if(i+1>=src_size)
            {
                return failure;
            }
            if(little_endian)
            {
                wc2 = src[i] | ((uint32_t)src[i+1] << 8);
            }
            else 
            {
                wc2 = ((uint32_t)src[i] << 8) | src[i+1];
            }
            if (wc2 < 0xDC00 || wc2 > 0xDFFF)
            return failure;

            i+=2;
            
            codepoint = 0x10000 +
            (((uint32_t)wc - 0xD800) << 10) +
            ((uint32_t)wc2 - 0xDC00);
        }
        else if (wc >= 0xDC00 && wc <= 0xDFFF)
        {
            printf("DATA INVALID\n");
            return failure;
        }
        else
        {
            codepoint = wc;
        }

        if (codepoint <= 0x7F)
        {
            if (j + 1 >= dest_size)
                return failure;

            dest[j++] = codepoint;
        }
        else if (codepoint <= 0x7FF)
        {
            if (j + 2 >= dest_size)
                return failure;

            dest[j++] = 0xC0 | (codepoint >> 6);
            dest[j++] = 0x80 | (codepoint & 0x3F);
        }
        else if (codepoint <= 0xFFFF)
        {
            if (j + 3 >= dest_size)
                return failure;

            dest[j++] = 0xE0 | (codepoint >> 12);
            dest[j++] = 0x80 | ((codepoint >> 6) & 0x3F);
            dest[j++] = 0x80 | (codepoint & 0x3F);
        }
        else
        {
            if (j + 4 >= dest_size)
                return failure;

            dest[j++] = 0xF0 | (codepoint >> 18);
            dest[j++] = 0x80 | ((codepoint >> 12) & 0x3F);
            dest[j++] = 0x80 | ((codepoint >> 6) & 0x3F);
            dest[j++] = 0x80 | (codepoint & 0x3F);
        }

   


    }
    dest[j] = '\0';
    return success;
}

// Status process_comment(MP3 *mp3, unsigned char *data, unsigned int size)
// {
//     unsigned int i;
//     unsigned int offset = 4;

//     if (size < 4)
//     {
//         return failure;
//     }

//     // Check encoding
//     if (data[0] != 0)
//     {
//         printf("Currently supporting encoding 0 only\n");
//         return failure;
//     }

//     // Store total comment frame size
//     mp3->comment_size = size;

//     // Store language
//     memcpy(mp3->language, data + 1, 3);
//     mp3->language[3] = '\0';

//     // Find description terminator
//     for (i = 4; i < size; i++)
//     {
//         if (data[i] == '\0')
//         {
//             offset = i + 1;
//             break;
//         }
//     }

//     // Calculate description size excluding null terminator
//     mp3->description_size = offset - 5;

//     // Store description
//     if (mp3->description_size >= sizeof(mp3->description))
//     {
//         return failure;
//     }

//     memcpy(mp3->description, data + 4, mp3->description_size);
//     mp3->description[mp3->description_size] = '\0';

//     // Calculate comment content size
//     mp3->content_size = size - offset;

//     // Store actual comment content
//     if (mp3->content_size >= sizeof(mp3->comment))
//     {
//         return failure;
//     }

//     memcpy(mp3->comment, data + offset, mp3->content_size);
//     mp3->comment[mp3->content_size] = '\0';

//     return success;
// }


Status process_comment(MP3 *mp3, unsigned char *data, unsigned int size)
{
    unsigned int i;
    unsigned int offset = 4;
    unsigned int encoding = data[0];

    if (size < 4)
    {
        return failure;
    }

    if (encoding != 0 && encoding != 1)
    {
        printf("Unsupported comment encoding\n");
        return failure;
    }

    mp3->comment_size = size;

    // Store language
    memcpy(mp3->language, data + 1, 3);
    mp3->language[3] = '\0';

    // Find description terminator
    if (encoding == 0)
    {
        for (i = 4; i < size; i++)
        {
            if (data[i] == '\0')
            {
                offset = i + 1;
                break;
            }
        }
    }
    else
    {
        for (i = 4; i + 1 < size; i += 2)
        {
            if (data[i] == '\0' && data[i + 1] == '\0')
            {
                offset = i + 2;
                break;
            }
        }
    }

    // Make sure description terminator was found
    if (offset == 4)
    {
        return failure;
    }

    // Calculate description size
    mp3->description_size = offset - 4;

    if (encoding == 0)
    {
        mp3->description_size--;

        if (mp3->description_size >= sizeof(mp3->description))
            return failure;

        memcpy(mp3->description, data + 4,
               mp3->description_size);

        mp3->description[mp3->description_size] = '\0';
    }
    else
    {
        if (mp3->description_size < 2)
            return failure;

        if (utf16_to_utf8(data + 4, mp3->description_size,
                          mp3->description,
                          sizeof(mp3->description)) != success)
            return failure;
    }

    // Calculate comment content size
    mp3->content_size = size - offset;

    if (encoding == 0)
    {
        if (mp3->content_size >= sizeof(mp3->comment))
            return failure;

        memcpy(mp3->comment, data + offset,
               mp3->content_size);

        mp3->comment[mp3->content_size] = '\0';
    }
    else
    {
        if (mp3->content_size == 0)
        {
            mp3->comment[0] = '\0';
        }
        else if (utf16_to_utf8(data + offset, mp3->content_size,
                               mp3->comment,
                               sizeof(mp3->comment)) != success)
        {
            return failure;
        }
    }

    return success;
}


