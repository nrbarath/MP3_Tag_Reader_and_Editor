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

    // Pointers to each frame, in the same order as supportedFrames
    Frame *ptrFrames[FRAME_COUNT] = {
        &metaData.artist, 
        &metaData.title, 
        &metaData.album, 
        &metaData.year, 
        &metaData.contentType, 
        &metaData.comment
    };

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
        // Allocate memory dynamically according to frame size
        char *frameContent = malloc(frame.size);
        if (frameContent == NULL) {
            fprintf(stderr, "Memory allocation failed for frame content\n");
            freeFrames(&metaData);
            fclose(fp);
            return;
        }
        // Read the frame content excluding the encoding byte
        if (fread(frameContent, frame.size - 1, 1, fp) != 1) {
            free(frameContent); // free memory
            break;
        }
        // Add null terminator to make the content a valid string
        // Terminated later after checking last character
        // frameContent[frame.size - 1] = '\0';

        // Remove extra null bytes from the end of the frame content
        uint length = frame.size - 1;
        while (length > 0 && frameContent[length - 1] == '\0') {
            length--;
        }
        // Replace embedded null bytes between multivalues with the value separator
        for (uint i = 0; i < length; i++) {
            if (frameContent[i] == '\0') {
                frameContent[i] = VALUE_SEPARATOR;
            }
        }
        // Add the final null terminator after processing the content
        frameContent[length] = '\0';

        // Hand the buffer over to the matching frame. From here on the corresponding frame owns it and freeFrames() releases it. 
        free(ptrFrames[frameType]->content);
        ptrFrames[frameType]->content = frameContent;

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
    // Free all allocated memory in frames
    if (metaData->title.content) {
        free(metaData->title.content);
        metaData->title.content = NULL;
    }
    if (metaData->artist.content) {
        free(metaData->artist.content);
        metaData->title.content = NULL;
    }
    if (metaData->album.content) {
        free(metaData->album.content);
        metaData->title.content = NULL;
    }
    if (metaData->year.content) {
        free(metaData->year.content);
        metaData->title.content = NULL;
    }
    if (metaData->contentType.content) {
        free(metaData->contentType.content);
        metaData->title.content = NULL;
    }
    if (metaData->comment.content) {
        free(metaData->comment.content);
        metaData->title.content = NULL;
    }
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