
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>

#include "mp3.h"

#define V22 2
#define V23 3


// CONVERT SYNCSAFE SIZE INTO INTEGER
static uint32_t get_syncsafe(unsigned char *p)
{
    return ((uint32_t)(p[0] & 0x7F) << 21) |
           ((uint32_t)(p[1] & 0x7F) << 14) |
           ((uint32_t)(p[2] & 0x7F) << 7) |
           (uint32_t)(p[3] & 0x7F);
}


// CONVERT INTEGER INTO SYNCSAFE SIZE
static void put_syncsafe(unsigned char *p, uint32_t size)
{
    p[0] = (size >> 21) & 0x7F;
    p[1] = (size >> 14) & 0x7F;
    p[2] = (size >> 7) & 0x7F;
    p[3] = size & 0x7F;
}


// GET CORRESPONDING FRAME ID
static const char *get_frame_id(char *option, int version)
{
    if (version == V23)
    {
        if (strcmp(option, "-t") == 0) return "TIT2";
        if (strcmp(option, "-T") == 0) return "TRCK";
        if (strcmp(option, "-a") == 0) return "TPE1";
        if (strcmp(option, "-A") == 0) return "TALB";
        if (strcmp(option, "-y") == 0) return "TYER";
        if (strcmp(option, "-c") == 0) return "COMM";
        if (strcmp(option, "-g") == 0) return "TCON";
    }

    else if (version == V22)
    {
        if (strcmp(option, "-t") == 0) return "TT2";
        if (strcmp(option, "-T") == 0) return "TRK";
        if (strcmp(option, "-a") == 0) return "TP1";
        if (strcmp(option, "-A") == 0) return "TAL";
        if (strcmp(option, "-y") == 0) return "TYE";
        if (strcmp(option, "-c") == 0) return "COM";
        if (strcmp(option, "-g") == 0) return "TCO";
    }

    return NULL;
}


// WRITE NEW FRAME
static Status write_new_frame(
    FILE *out,
    const char *frame_id,
    const char *value,
    int version,
    unsigned char *old_header)
{
    uint32_t value_len = strlen(value);
    uint32_t size;

    unsigned char header[10] = {0};
    unsigned char encoding = 0;

    int is_comment =
        (strcmp(frame_id, "COMM") == 0 ||
         strcmp(frame_id, "COM") == 0);

    if (is_comment)
    {
        size = value_len + 5;
    }
    else
    {
        size = value_len + 1;
    }

    // ID3 VERSION 2.2
    if (version == V22)
    {
        if (size > 0xFFFFFF)
            return failure;

        memcpy(header, frame_id, 3);

        header[3] = (size >> 16) & 0xFF;
        header[4] = (size >> 8) & 0xFF;
        header[5] = size & 0xFF;

        if (fwrite(header, 1, 6, out) != 6)
            return failure;
    }

    // ID3 VERSION 2.3
    else
    {
        memcpy(header, frame_id, 4);

        header[4] = (size >> 24) & 0xFF;
        header[5] = (size >> 16) & 0xFF;
        header[6] = (size >> 8) & 0xFF;
        header[7] = size & 0xFF;

        if (old_header != NULL)
        {
            header[8] = old_header[8];
            header[9] = 0;
        }

        if (fwrite(header, 1, 10, out) != 10)
            return failure;
    }

    // TEXT ENCODING: ISO-8859-1
    if (fwrite(&encoding, 1, 1, out) != 1)
        return failure;

    // COMMENT FRAME
    if (is_comment)
    {
        // Language
        if (fwrite("eng", 1, 3, out) != 3)
            return failure;

        // Empty description terminator
        if (fputc(0, out) == EOF)
            return failure;
    }

    // WRITE METADATA VALUE
    if (value_len > 0)
    {
        if (fwrite(value, 1, value_len, out) != value_len)
            return failure;
    }

    return success;
}


// MAIN EDIT FUNCTION
Status edit_mp3(char *option, char *value, char *filename)
{
    FILE *in = NULL;
    FILE *out = NULL;

    unsigned char header[10];
    unsigned char frame_header[10];

    unsigned char *frame_data = NULL;

    char *temp_name = NULL;

    const char *target_id;

    uint32_t tag_size;
    uint32_t remaining;
    uint32_t frame_size;
    uint32_t new_tag_size;

    int version;
    int frame_header_size;
    int id_size;
    int found = 0;
    int ret = failure;
    int ch;

    long frame_pos;

    // VALIDATE OPTION
    if (strcmp(option, "-t") != 0 &&
        strcmp(option, "-T") != 0 &&
        strcmp(option, "-a") != 0 &&
        strcmp(option, "-A") != 0 &&
        strcmp(option, "-y") != 0 &&
        strcmp(option, "-c") != 0 &&
        strcmp(option, "-g") != 0)
    {
        printf("Invalid editing option\n");
        return failure;
    }

    if (value == NULL || value[0] == '\0')
    {
        printf("Metadata value cannot be empty\n");
        return failure;
    }

    // VALIDATE FILE EXTENSION
    char *ext = strrchr(filename, '.');

    if (ext == NULL || strcasecmp(ext, ".mp3") != 0)
    {
        printf("Invalid MP3 filename\n");
        return failure;
    }

    // OPEN ORIGINAL FILE
    in = fopen(filename, "rb");

    if (in == NULL)
    {
        perror("File opening failed");
        return failure;
    }

    // READ ID3 HEADER
    if (fread(header, 1, 10, in) != 10)
    {
        printf("Unable to read ID3 header\n");
        goto cleanup;
    }

    if (memcmp(header, "ID3", 3) != 0)
    {
        printf("ID3v2 tag not found\n");
        goto cleanup;
    }

    version = header[3];

    if (version != V22 && version != V23)
    {
        printf("Only ID3v2.2 and ID3v2.3 are supported\n");
        goto cleanup;
    }

    // CHECK UNSYNCHRONISATION
    if (header[5] & 0x80)
    {
        printf("Unsynchronised tags are not supported\n");
        goto cleanup;
    }

    // CHECK COMPRESSION
    if (version == V22 && (header[5] & 0x40))
    {
        printf("Compressed ID3v2.2 tags are not supported\n");
        goto cleanup;
    }

    // GET TAG SIZE
    tag_size = get_syncsafe(&header[6]);

    remaining = tag_size;

    // GET FRAME HEADER SIZE
    frame_header_size = (version == V23) ? 10 : 6;

    id_size = (version == V23) ? 4 : 3;

    // GET TARGET FRAME
    target_id = get_frame_id(option, version);

    if (target_id == NULL)
    {
        printf("Invalid frame option\n");
        goto cleanup;
    }

    // CREATE TEMPORARY FILE
    temp_name = malloc(strlen(filename) + 5);

    if (temp_name == NULL)
        goto cleanup;

    sprintf(temp_name, "%s.tmp", filename);

    out = fopen(temp_name, "wb+");

    if (out == NULL)
    {
        perror("Temporary file creation failed");
        goto cleanup;
    }

    // RESERVE HEADER SPACE
    if (fwrite(header, 1, 10, out) != 10)
        goto cleanup;

    // HANDLE EXTENDED HEADER FOR VERSION 2.3
    if (version == V23 && (header[5] & 0x40))
    {
        unsigned char ext_bytes[4];
        unsigned char *ext_data = NULL;

        uint32_t ext_size;

        if (remaining < 4)
            goto cleanup;

        if (fread(ext_bytes, 1, 4, in) != 4)
            goto cleanup;

        ext_size =
            ((uint32_t)ext_bytes[0] << 24) |
            ((uint32_t)ext_bytes[1] << 16) |
            ((uint32_t)ext_bytes[2] << 8) |
            ext_bytes[3];

        if (ext_size > remaining - 4)
            goto cleanup;

        if (fwrite(ext_bytes, 1, 4, out) != 4)
            goto cleanup;

        ext_data = malloc(ext_size ? ext_size : 1);

        if (ext_data == NULL)
            goto cleanup;

        if (fread(ext_data, 1, ext_size, in) != ext_size ||
            fwrite(ext_data, 1, ext_size, out) != ext_size)
        {
            free(ext_data);
            goto cleanup;
        }

        free(ext_data);

        remaining -= (4 + ext_size);
    }

    // READ EXISTING FRAMES
    while (remaining >= (uint32_t)frame_header_size)
    {
        if (fread(frame_header, 1, frame_header_size, in)
            != (size_t)frame_header_size)
        {
            goto cleanup;
        }

        // CHECK PADDING
        if (frame_header[0] == 0)
            break;

        // GET FRAME SIZE
        if (version == V23)
        {
            frame_size =
                ((uint32_t)frame_header[4] << 24) |
                ((uint32_t)frame_header[5] << 16) |
                ((uint32_t)frame_header[6] << 8) |
                frame_header[7];
        }
        else
        {
            frame_size =
                ((uint32_t)frame_header[3] << 16) |
                ((uint32_t)frame_header[4] << 8) |
                frame_header[5];
        }

        // VALIDATE FRAME SIZE
        if (frame_size > remaining - frame_header_size)
            goto cleanup;

        frame_data = malloc(frame_size ? frame_size : 1);

        if (frame_data == NULL)
            goto cleanup;

        if (fread(frame_data, 1, frame_size, in) != frame_size)
            goto cleanup;

        // CHECK TARGET FRAME
        if (!found &&
            memcmp(frame_header, target_id, id_size) == 0)
        {
            printf("Existing frame found: %s\n", target_id);

            if (write_new_frame(
                    out,
                    target_id,
                    value,
                    version,
                    frame_header) == failure)
            {
                goto cleanup;
            }

            found = 1;
        }

        // COPY OTHER FRAMES WITHOUT MODIFICATION
        else
        {
            if (fwrite(frame_header, 1, frame_header_size, out)
                != (size_t)frame_header_size)
            {
                goto cleanup;
            }

            if (fwrite(frame_data, 1, frame_size, out)
                != frame_size)
            {
                goto cleanup;
            }
        }

        free(frame_data);
        frame_data = NULL;

        remaining -= frame_header_size + frame_size;
    }

    // INSERT FRAME IF IT DOES NOT EXIST
    if (!found)
    {
        printf("Frame not found. Adding new frame: %s\n", target_id);

        if (write_new_frame(
                out,
                target_id,
                value,
                version,
                NULL) == failure)
        {
            goto cleanup;
        }
    }

    // CALCULATE NEW TAG SIZE
    frame_pos = ftell(out);

    if (frame_pos < 10)
        goto cleanup;

    new_tag_size = (uint32_t)(frame_pos - 10);

    if (new_tag_size > 0x0FFFFFFF)
    {
        printf("New tag is too large\n");
        goto cleanup;
    }

    // MOVE TO AUDIO DATA
    if (fseek(in, 10L + tag_size, SEEK_SET) != 0)
        goto cleanup;

    if (fseek(out, 0, SEEK_END) != 0)
        goto cleanup;

    // COPY ORIGINAL AUDIO DATA
    while ((ch = fgetc(in)) != EOF)
    {
        if (fputc(ch, out) == EOF)
            goto cleanup;
    }

    if (ferror(in))
        goto cleanup;

    // UPDATE TAG SIZE IN HEADER
    put_syncsafe(&header[6], new_tag_size);

    if (fseek(out, 0, SEEK_SET) != 0)
        goto cleanup;

    if (fwrite(header, 1, 10, out) != 10)
        goto cleanup;

    // CLOSE FILES
    if (fclose(out) != 0)
    {
        out = NULL;
        goto cleanup;
    }

    out = NULL;

    if (fclose(in) != 0)
    {
        in = NULL;
        goto cleanup;
    }

    in = NULL;

    // REPLACE ORIGINAL FILE
    if (rename(temp_name, filename) != 0)
    {
        perror("Unable to replace original MP3");
        goto cleanup;
    }

    printf("\nMetadata updated successfully!\n");
    printf("Updated frame: %s\n", target_id);

    ret = success;

cleanup:

    if (frame_data != NULL)
        free(frame_data);

    if (in != NULL)
        fclose(in);

    if (out != NULL)
        fclose(out);

    if (ret == failure && temp_name != NULL)
        remove(temp_name);

    free(temp_name);

    return ret;
}
