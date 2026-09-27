#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mp3.h"


/* List of ID3v2 frame IDs that this program supports */
const char *supportedFrames[FRAME_COUNT] = {
    "TPE1", 
    "TIT2", 
    "TALB", 
    "TYER", 
    "TCON", 
    "COMM"
};


/* Parses and extracts ID3v2 tags from the MP3 file */
void view (const char *filename) {
    
    // Initialise the MP3TagDetails structure to zero
    MP3TagDetails metaData = {0};

    /* Open the MP3 file in read binary mode */
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        perror("Error : File not opened");
        return;
    }

    // /* Skip ID3v2 Main Header (10 bytes) */
    // fseek(fp, 10, SEEK_SET);

    /* Read the Header */
    // Read the Header ID
    if (fread(metaData.id3header.identifier, 3, 1, fp) != 1) {
        printf("The header of ID3 tags is corrupted.\n");
        fclose(fp);
        return;
    }
    // Check if the ID is for the Supported Tag
    if (strncmp(metaData.id3header.identifier, "ID3", 3) != 0) {
        printf("Error : This Program only supports ID3 tags.\n");
        fclose(fp);
        return ;
    }
    // Read the Tag major version number
    if (fread(&metaData.id3header.version_major, 1, 1, fp) != 1) {
        printf("The header of ID3 tags is corrupted.\n");
        fclose(fp);
        return;
    }
    // Read the Tag minor version number
    if (fread(&metaData.id3header.version_minor, 1, 1, fp) != 1) {
        printf("The header of ID3 tags is corrupted.\n");
        fclose(fp);
        return;
    }
    // Read the Tag flags
    if (fread(&metaData.id3header.flags, 1, 1, fp) != 1) {
        printf("The header of ID3 tags is corrupted.\n");
        fclose(fp);
        return;
    }
    // Read the Tag size, which contains the size of the tag excluding the header
    uint tag_size;
    if (fread(&tag_size, 4, 1, fp) != 1 || tag_size <= 0) {
        printf("The header of ID3 tags is corrupted.\n");
        fclose(fp);
        return;
    }
    // Convert the tag_size into corresponding usable integer value
    tag_size = convertEndian(tag_size);
    tag_size = convertSyncSafe(tag_size);
    metaData.id3header.size = tag_size;

    // Keep track of end of tag MetaData and current offset
    uint tag_end_offset = tag_size + 10;
    uint current_offset = 10;

    /* Loop to find and process target metadata frames */
    while (current_offset < tag_end_offset) {
        Frame frame = {0};

        // Read the 4-byte frame identifier
        if (fread(frame.id, 4, 1, fp) != 1) {
            break;
        }

        /* If we hit padding zeroes (end of tags), stop looping */
        if (frame.id[0] == 0) {
            break;
        }
        
        /* Match the frame ID against our supported list */
        int frameType = -1;
        for (int j = 0; j < FRAME_COUNT; j++) {
            if (strncmp(frame.id, supportedFrames[j], 4) == 0) {
                frameType = j;
                break;
            }
        }

        // Read the 4-byte frame size component
        if (fread(&frame.size, 4, 1, fp) != 1) {
            break;
        }
        // Convert size integer from Big-Endian to Little-Endian
        frame.size = convertEndian(frame.size);

        // Read the 2-byte frame flags
        if (fread(frame.flags, 2, 1, fp) != 1) {
            break;
        }

        /* If frame is unsupported, skip its content and keep looking */
        if (frameType < 0) {
            fseek(fp, frame.size, SEEK_CUR);
            current_offset = current_offset + 10 + frame.size;  // Update current_offset
            continue;
        }
        /* If frameSize is less than or equal to 1 skip the frame */
        if (frame.size <= 1) {
            fseek(fp, frame.size, SEEK_CUR);
            current_offset = current_offset + 10 + frame.size;  // Update current_offset
            continue;
        }

        // Skip the 1-byte text encoding flag at start of content
        fseek(fp, 1, SEEK_CUR);

        /* Read tag text content and null-terminate string securely */
        char *frameContent = malloc(frame.size);
        if (frameContent == NULL) {
            printf("Memory allocation failed\n");
            freeFrames(&metaData);
            fclose(fp);
            return;
        }
        if (fread(frameContent, frame.size - 1, 1, fp) != 1) {
            free(frameContent); // free memory
            break;
        }
        frameContent[frame.size - 1] = '\0';

        /* Copy the content string into the matching structure variable */
        // Allocate memory dynamically according to frame size
        int memory_allocation_fail = 0;     // To mark the failure of memory allocation for individual frames
        switch(frameType) {
            case 0 :
                metaData.artist.content = malloc(frame.size);
                if (metaData.artist.content == NULL) {
                    printf("Error allocating memory for artist\n");
                    memory_allocation_fail = 1;
                    break;
                } 
                strcpy(metaData.artist.content, frameContent);
                break;
            case 1 :
                metaData.title.content = malloc(frame.size);
                if (metaData.title.content == NULL) {
                    printf("Error allocating memory for title\n");
                    memory_allocation_fail = 1;
                    break;
                } 
                strcpy(metaData.title.content, frameContent);
                break;
            case 2 :
                metaData.album.content = malloc(frame.size);
                if (metaData.album.content == NULL) {
                    printf("Error allocating memory for album\n");
                    memory_allocation_fail = 1;
                    break;
                }
                strcpy(metaData.album.content, frameContent);
                break;
            case 3 :
                metaData.year.content = malloc(frame.size);
                if (metaData.year.content == NULL) {
                    printf("Error allocating memory for year\n");
                    memory_allocation_fail = 1;
                    break;
                }
                strcpy(metaData.year.content, frameContent);
                break;
            case 4 :
                metaData.contentType.content = malloc(frame.size);
                if (metaData.contentType.content == NULL) {
                    printf("Error allocating memory for contentType\n");
                    memory_allocation_fail = 1;
                    break;
                }
                strcpy(metaData.contentType.content, frameContent);
                break;
            case 5 :
                metaData.comment.content = malloc(frame.size);
                if (metaData.comment.content == NULL) {
                    printf("Error allocating memory for comment\n");
                    memory_allocation_fail = 1;
                    break;
                }
                strcpy(metaData.comment.content, frameContent);
                break;
        }
        // Free the buffer memory allocated;
        free(frameContent);

        // If memory was not allocated properly free already allocated memory
        if (memory_allocation_fail) {
            freeFrames(&metaData);
            fclose(fp);
            return;
        }

        // Update current_offset
        current_offset = current_offset + 10 + frame.size;
    }

    /* Close file stream */
    fclose(fp);

    /* Print the MetaData */
    display(&metaData);
    
    /* Free the allocated memory */
    freeFrames(&metaData);

    return;
}

/* Swaps 32-bit integer byte ordering between Endian formats */
uint convertEndian(uint size) {
    return (
        ((size & 0xFF000000) >> 24) | 
        ((size & 0x00FF0000) >> 8) | 
        ((size & 0x0000FF00) << 8) | 
        ((size & 0x000000FF) << 24)
    );
}

/* Converts SyncSafe Integer to Integer value */
uint convertSyncSafe(uint size) {
    return (
        (size & 0x0000007F) | 
        ((size & 0x00007F00) >> 1) | 
        ((size & 0x007F0000) >> 2) | 
        ((size & 0x7F000000) >> 3)
    );
}

void freeFrames(MP3TagDetails *metaData) {
    if (metaData->title.content) free(metaData->title.content);
    if (metaData->artist.content) free(metaData->artist.content);
    if (metaData->album.content) free(metaData->album.content);
    if (metaData->year.content) free(metaData->year.content);
    if (metaData->contentType.content) free(metaData->contentType.content);
    if (metaData->comment.content) free(metaData->comment.content);
}

/* Function to print the MetaData */
void display(MP3TagDetails *metaData) {
    printf("---------------------------------------------------------------------\n");
    printf("-------------------------- MP3 TAG DETAILS --------------------------\n");
    printf("---------------------------------------------------------------------\n");
    printf("Header ID    : %.3s\n", metaData->id3header.identifier);
    printf("Tag version  : 2.%d.%d\n", metaData->id3header.version_major, metaData->id3header.version_minor);
    printf("Header flag  : %d\n", metaData->id3header.flags);
    printf("Tag Size     : %u Bytes\n", metaData->id3header.size);
    printf("---------------------------------------------------------------------\n");
    printf("Title Name   : %s\n", metaData->title.content ? metaData->title.content : "Not available");
    printf("Artist Name  : %s\n", metaData->artist.content ? metaData->artist.content : "Not available");
    printf("Year         : %s\n", metaData->year.content ? metaData->year.content : "Not available");
    printf("Album Name   : %s\n", metaData->album.content ? metaData->album.content : "Not available");
    printf("Content Type : %s\n", metaData->contentType.content ? metaData->contentType.content : "Not available");
    printf("Comment      : %s\n", metaData->comment.content ? metaData->comment.content : "Not available");
    printf("---------------------------------------------------------------------\n");
}