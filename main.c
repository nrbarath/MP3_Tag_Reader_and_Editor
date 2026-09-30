/**
 * Name         : Barath NR
 * Register no. : 26018_361
 * Project Name : MP3 Tag Reader and Editor
 * Start date   : 21/09/26
 * End date     : 30/09/26
*/


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mp3.h"

int main(int argc, char *argv[]) {
    /* Check if any command-line argument is provided */
    if (argc < 2) {
        printf("---------------------------------------------------------------------\n");
        printf("Error : No valid arguments found!\n");
        printf("---------------------------------------------------------------------\n");
        printf("Use -h or -help to view instructions.\n");
        printf("mp3tag -h  or  mp3tag -help  -->  Help manual\n");
        printf("---------------------------------------------------------------------\n");
        return 1;
    }

    /* Display help manual when -h or -help is given */
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "-help") == 0) {
        help();     // Call function to display instructions
        return 0;
    }

    /* Check if filename argument is provided */
    if (argc < 3) {
        printf("---------------------------------------------------------------------\n");
        printf("Error : filename not found in arguments!\n");
        printf("Minimum 3 arguments is needed for viewing and 5 for editing\n");
        printf("filename should be the 3rd argument\n");
        printf("---------------------------------------------------------------------\n");
        printf("Use -h or -help to view instructions.\n");
        printf("mp3tag -h  or  mp3tag -help  -->  Help manual\n");
        printf("---------------------------------------------------------------------\n");
        return 1;
    }

    /* Find the file extension from the given filename and check if it is .mp3 file */
    char *extension = strrchr(argv[2], '.');
    if (extension == NULL || strcmp(extension, ".mp3") != 0) {
        printf("---------------------------------------------------------------------\n");
        printf("Error : Provided file is not a .mp3 file\n");
        printf("please enter a .mp3 file\n");
        printf("---------------------------------------------------------------------\n");
        return 1;
    }

    /* Check if the user selected view or edit operation */
    if (strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "-view") == 0) {
        // Call the view function to display MP3 tag information
        view(argv[2]);
        return 0;
    }
    else if (strcmp(argv[1], "-e") == 0 || strcmp(argv[1], "-edit") == 0) {
        // Check whether all required editor arguments are provided
        if (argc < 5) {
            printf("---------------------------------------------------------------------\n");
            printf("Error : For mp3tag editor, minimum 5 arguments are needed.\n");
            printf("mp3tag -e <filename> <flag> <new_content>     -->  Edit MP3tag\n");
            printf("mp3tag -edit <filename> <flag> <new_content>  -->  Edit MP3tag\n");
            printf("---------------------------------------------------------------------\n");
            printf("Use -h or -help to view instructions.\n");
            printf("mp3tag -h  or  mp3tag -help  -->  Help manual\n");
            printf("---------------------------------------------------------------------\n");
            return 1;
        }

        /* Combine all remaining arguments after option flag into one multiword argument */
        // Find the total length of content
        int content_length = 0;
        for (int i = 4; i < argc; i++) {
            content_length = content_length + strlen(argv[i]) + 1; // + 1 per word for joining spaces or final '\0' 
        }
        // Dynamically allocate memory for storing new content
        char *content = malloc(content_length);
        if (content == NULL) {
            fprintf(stderr, "Memory allocation failed for multi-word argument\n");
            return 1;
        }
        content[0] = '\0';
        for (int i = 4; i < argc; i++) {
            strcat(content, argv[i]);
            if (i < argc - 1) {
                strcat(content, " ");
            }
        }

        // Call the edit function with filename, option flag and new content
        edit(argv[2], argv[3], content);
        free(content);  // Free Memory
        return 0;
    }
    else {
        // Handle an invalid command or mode
        printf("---------------------------------------------------------------------\n");
        printf("Invalid arguments\n");
        printf("---------------------------------------------------------------------\n");
        printf("Use -h or -help to view instructions.\n");
        printf("mp3tag -h  or  mp3tag -help  -->  Help manual\n");
        printf("---------------------------------------------------------------------\n");
        return 1;
    }

    return 0;
}

void help(void) {
    // Display Instructions
    printf("---------------------------------------------------------------------\n");
    printf("---------------------------- HELP MANUAL ----------------------------\n");
    printf("---------------------------------------------------------------------\n");
    printf("mp3tag -h  or  mp3tag -help  -->  Help manual\n");
    printf("mp3tag <mode> <filename> ...\n");
    printf("---------------------------------------------------------------------\n");
    /* Display reader commands */
    printf("--------------------------- MP3tag Reader ---------------------------\n");
    printf("mp3tag -v <filename>     -->  View MP3tag\n");
    printf("mp3tag -view <filename>  -->  View MP3tag\n");
    printf("---------------------------------------------------------------------\n");
    /* Display editor commands */
    printf("--------------------------- MP3tag Editor ---------------------------\n");
    printf("mp3tag -e <filename> <flag> <new_content>     -->  Edit MP3tag\n");
    printf("mp3tag -edit <filename> <flag> <new_content>  -->  Edit MP3tag\n");
    // Display available editing flags
    printf("edit flags : \n");
    printf("-t  or -title         -->  edit title frame\n");
    printf("-A  or -artist        -->  edit artist frame\n");
    printf("-a  or -album         -->  edit album frame\n");
    printf("-y  or -year          -->  edit year frame\n");
    printf("-c  or -contentType   -->  edit contentType frame\n");
    printf("-C  or -comment       -->  edit comment frame\n");
    printf("---------------------------------------------------------------------\n");
    return;
}