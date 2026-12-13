#ifndef MP3_H
#define MP3_H

typedef unsigned int uint32_t;


typedef struct
{
    char filename[100];
    char version[50];
    char major_version;
    unsigned  int audio_offset;
    unsigned int tag_size;
    int extended_flag;
    int compressed_flag;
    FILE  *fp;


    // Metadata storage
    char title[100];
    char artist[100];
    char album[100];
    char year[10];
    char genre[50];
    char track[10];

   unsigned int comment_size;
   unsigned int description_size;
   unsigned int content_size;

    char language[4];
    char description[100];
    char comment[200];



}MP3;

typedef enum 
{
    success,
    failure
}Status;

typedef enum 
{
    view,
    edit,
    help,
    unsupported
}Operation;

 Operation check_operation(char *argv[]);
 Status check_mp3_extension(char *argv[], MP3 *mp3);
 Status open_file(MP3 *mp3);
 Status check_header(MP3 *mp3);
 Status audio_offset(MP3 *mp3, char hed[]);
 Status Operation_call(MP3 *mp3);
 void check_extended_header(MP3 *mp3, char *hed);
 Status process_v22(MP3 *mp3);
 Status  process_v23(MP3 *mp3);


 Status read_save_frame(MP3 *mp3);

 Status read_frame_23(MP3 *mp3,uint32_t *remaining);
 Status read_frame_22(MP3 *mp3,uint32_t *remaining);


 Status save_frame_data_23(unsigned int frame_size,unsigned char *frame_id,MP3 *mp3);
 Status save_frame_data_22(uint32_t frame_size, unsigned char *frame_id, MP3 *mp3);


 void display_metadata(MP3 *mp3);

 int display_view(MP3 mp3, char *argv[]);

 Status utf16_to_utf8(unsigned char *src,uint32_t src_size,char *dest,uint32_t dest_size);

  Status  process_comment(MP3 *mp3,unsigned char *frame_data, unsigned int frame_size);

  void  display_help();

 
Status edit_mp3(char *option,char *value, char *filename);

 
#endif