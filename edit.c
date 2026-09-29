#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mp3.h"


/* Parses ID3v2 tags from the MP3 file and edit the required frames */
void edit(const char *filename, const char *option, const char *content) {
    
    /* Open the original MP3 file in read binary mode */
    FILE *fp_og = fopen(filename, "rb");
    /* Create a temporary file to store the edited MP3 data */
    FILE *fp_new = fopen("temp.mp3", "wb");
    
    // Check if either file failed to open 
    if (fp_og == NULL || fp_new == NULL) {
        perror("Error : File not opened");
        if (fp_og) fclose(fp_og);
        if (fp_new)  {
            fclose(fp_new);
            remove("temp.mp3");
        }
        return;
    }
        
    // Convert the command-line option into the corresponding frame ID
    const char *frame_id = getOption(option);

    // Check whether the given option is supported
    if (frame_id == NULL) {
        printf("Given option for frame not supported\n");
        fclose(fp_og);
        fclose(fp_new);
        remove("temp.mp3");
        return;
    }

    // A COMM frame is language + description + NUL + text, so the separators in it must be NUL byte
    int is_comment = (strcmp(frame_id, "COMM") == 0);
    
    // Create a buffer to store the 10-byte ID3 header
    char header_buffer[10];

    // Read the 10-byte ID3 header from the original file
    if (fread(header_buffer, 1, 10, fp_og) != 10) {
        printf("Incomplete Tag Header\n");
        fclose(fp_og);
        fclose(fp_new);
        remove("temp.mp3");
        return;
    }
    // Check whether the file contains an ID3 tag
    if (strncmp(header_buffer, "ID3", 3) != 0) {
        printf("Error : This Program only supports ID3 tags.\n");
        fclose(fp_og);
        fclose(fp_new);
        remove("temp.mp3");
        return ;
    }

    // Copy the original ID3 header into the new file 
    fwrite(header_buffer, 1, 10, fp_new);
            

    // Variable to store the old tag size
    uint old_tag_size;
    // Move to the tag size field in the original header and read it 
    fseek(fp_og, 6, SEEK_SET);
    if (fread(&old_tag_size, 4, 1, fp_og) != 1) {
        fclose(fp_og);
        fclose(fp_new);
        remove("temp.mp3");
        return;
    }
    // Convert the old_tag_size into corresponding usable integer value
    old_tag_size = convertEndian(old_tag_size);         // Big Endian to Little Endian
    old_tag_size = convertSyncSafe(old_tag_size);       // Convert the SyncSafe to usable integer
    /*
    // printf("Old tag size: %u\n", old_tag_size);      // for testing and debugging
    */
    // Keep track of end of tag MetaData and current offset
    uint tag_end_offset = old_tag_size + 10;
    uint current_offset = 10;

    // Create a flag for edit status
    int tag_edited = 0;
    // Store the size of the original and new frame
    uint old_frame_size = 0;
    uint new_frame_size = 0;

    /* Read and process the frames one by one */
    while (current_offset < tag_end_offset) {
        // Buffer for frame ID, flags and original frame size
        char id[5] = {0};
        uchar flags[2] = {0};
        uint og_size;
        uint frame_size;
        
        // Read the id, size and flags
        if (fread(id, 1, 4, fp_og) != 4) {
            break;
        }
        if (id[0] == 0) {     // Stop the loop if encountering padded zeros i.e. end of frames
            fwrite(id, 1, 4, fp_new); // Write the read bytes into new file so as not to skip it
            break;
        }
        if (fread(&og_size, 4, 1, fp_og) != 1) {
            break;
        }
        if (fread(flags, 1, 2, fp_og) != 2) {
            break;
        }

        // Convert the frame size into a usable integer value
        frame_size = convertEndian(og_size);
        /*
        // printf("Frame: %.4s | Size: %u\n", id, frame_size);      // for testing and debugging
        */

        /* Check if the current frame is the frame that needs editing */
        if (strcmp(id, frame_id) == 0) {
            // Assign frame_size to old_frame_size
            old_frame_size = frame_size;
            // Calculate the new frame size including the encoding byte
            new_frame_size = strlen(content) + 1;

            /*
            // printf("Editing frame: %.4s\n", id);             // for testing and debugging
            // printf("Old frame size: %u\n", old_frame_size);  // for testing and debugging
            // printf("New frame size: %u\n", new_frame_size);  // for testing and debugging
            */

            // Convert the new frame size to big-endian format to store it in new file
            uint new_size = convertEndian(new_frame_size);

            // Write the frame id, new frame size and original unchanged flags into new file
            fwrite(id , 1, 4, fp_new);
            fwrite(&new_size, 1, 4, fp_new);
            fwrite(flags, 1, 2, fp_new);

            // Set text encoding to 0
            uchar encode = 0; 
            // Write the encoding byte
            fwrite(&encode, 1, 1, fp_new);
            // Write the new text content. only in COMM frame every separator becomes a NUL byte
            for(uint i = 0; i < new_frame_size - 1; i++) {
                if (is_comment && content[i] == VALUE_SEPARATOR) {
                    fputc('\0', fp_new);
                }
                else {
                    fputc(content[i], fp_new);
                }
            }
            
            
            // Skip the old frame content in the original file
            if (frame_size > 0) {
                fseek(fp_og, frame_size, SEEK_CUR);   
            }

            // Mark that a frame was successfully edited
            tag_edited = 1;
        }
        else {
            // Copy the unchanged frame ID, size and flags to the new file
            fwrite(id , 1, 4, fp_new);
            fwrite(&og_size, 1, 4, fp_new);
            fwrite(flags, 1, 2, fp_new);

            // If the frame has no content, continue to the next frame
            if (frame_size == 0) {
                current_offset = current_offset + 10 + frame_size;  // Update current_offset
                continue;
            }
            // Allocate memory to store the frame content in buffer
            char *buffer = malloc(frame_size);
            if (buffer == NULL) {
                fprintf(stderr, "Memory allocation failed\n");
                fclose(fp_og);
                fclose(fp_new);
                remove("temp.mp3");
                return;
            }
            // Read the frame content from the original file
            if (fread(buffer, 1, frame_size, fp_og) != frame_size) {
                free(buffer);
                fclose(fp_og);
                fclose(fp_new);
                remove("temp.mp3");
                return;
            }
            // Copy the unchanged frame content to the new file
            fwrite(buffer, 1, frame_size, fp_new);

            // Release the memory used for the frame
            free(buffer);
        }
        // Update current_offset
        current_offset = current_offset + 10 + frame_size;
    }
    
    /* Use Buffer to copy the remaining MP3 audio data */
    char body_buffer[1024];

    // Stores the number of bytes read from the original file
    uint bytes_read;
    // Copy the remaining MP3 data in 1024-byte chunks
    while ((bytes_read = fread(body_buffer, 1, 1024, fp_og)) > 0) {
        fwrite(body_buffer, 1, bytes_read, fp_new);
    }

    /* Update the ID3 tag size only if a frame was edited */
    if (tag_edited) {
        // Variable to store the new tag size
        uint new_tag_size;

        // Calculate the new tag size after replacing the frame
        new_tag_size = old_tag_size - old_frame_size + new_frame_size;
        /*
        // printf("New tag size: %u\n", new_tag_size);      // for testing and debugging
        */

        // Convert the new size back to ID3 SyncSafe format
        new_tag_size = convertToSyncSafe(new_tag_size);     // Convert Integer value to SyncSafe
        new_tag_size = convertEndian(new_tag_size);         // Little Endian to Big Endian

        // Move back to tag size position in new file and update it
        fseek(fp_new, 6, SEEK_SET);
        // Write the updated tag size
        fwrite(&new_tag_size, 4, 1, fp_new);
    }

    /* Close both file streams */
    fclose(fp_og);
    fclose(fp_new);


    /* Replace the original file if the tag was successfully edited */
    if (tag_edited) {
        printf("MP3 tag edited successfully!\n");
        remove(filename);
        rename("temp.mp3", filename);
    }
    else {
        printf("Invalid Argument.\n");
        printf("MP3 not tag edited.\n");
        remove("temp.mp3");
    }

    return;
}


/* Converts the command-line editing option into its corresponding frame ID */
const char *getOption(const char *option) {
    if (strcmp(option, "-t") == 0 || strcmp(option, "-title") == 0) {
        return "TIT2";      // Title frame
    }
    if(strcmp(option, "-A") == 0 || strcmp(option, "-artist") == 0) {
        return "TPE1";      // Artist frame
    }
    if(strcmp(option, "-a") == 0 || strcmp(option, "-album") == 0) {
        return "TALB";      // Album frame
    }
    if(strcmp(option, "-y") == 0 || strcmp(option, "-year") == 0) {
        return "TYER";      // Year frame
    }
    if(strcmp(option, "-c") == 0 || strcmp(option, "-contentType") == 0) {
        return "TCON";      // ContentType frame
    }
    if(strcmp(option, "-C") == 0 || strcmp(option, "-comment") == 0) {
        return "COMM";      // COmment frame
    }
    
    return NULL;
}

/* Converts Integer value to SyncSafe Integer */
uint convertToSyncSafe(uint size) {
    return (
        (((size >> 21) & 0x7F) << 24) | 
        (((size >> 14) & 0x7F) << 16) | 
        (((size >> 7) & 0x7F) << 8) | 
        (size & 0x7F)
    );
}