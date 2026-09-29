#ifndef HEADER_H
#define HEADER_H

#define VALUE_SEPARATOR '/'
#define FRAME_COUNT 6           // Number of supported ID3 frames
// #define MAX_TAG_SIZE 100        // Maximum size for tag values 

typedef unsigned int uint;
typedef unsigned char uchar; 


/* ID3v2 Header */
typedef struct {
    char identifier[3];         // "ID3"
    uchar version_major;
    uchar version_minor;
    uchar flags;
    uint size;
} ID3Header;

/* Frame */
typedef struct {
    char id[4];
    uint size;
    uchar flags[2];
    char* content;
} Frame;

/* MP3 Tag Information */
typedef struct {
    ID3Header id3header;
    Frame artist;               // TPE1
    Frame title;                // TIT2
    Frame album;                // TALB
    Frame year;                 // TYER
    Frame contentType;          // TCON
    Frame comment;              // COMM
} MP3TagDetails;


/* Supported ID3v2.3 frame IDs */
extern const char *supportedFrames[FRAME_COUNT];


void help(void);
void view (const char *filename);
void edit(const char *filename, const char *option, const char *content);

void display(MP3TagDetails *metaData);
const char *getOption(const char *option);
void freeFrames(MP3TagDetails *metaData);
uint convertEndian(uint size);
uint convertSyncSafe(uint size);
uint convertToSyncSafe(uint size);


#endif