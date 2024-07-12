#include "archive-utils.h"
#include "docker-registry-env.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

int untar_uncompress_into(char *tar_filename, char *tar_type) {
    char *sys_command = get_tar_sys_command_for(tar_type);
    if (sys_command == NULL) {
        return -1;
    }

    // Split the sys_command into the command and its options
    char *command = strtok(sys_command, " ");
    char *options[10];
    int i = 0;

    while (command != NULL) {
        options[i++] = command;
        command = strtok(NULL, " ");
    }

    // Append tar_filename to options
    options[i++] = tar_filename;
    options[i] = NULL; // Null-terminate the array

    if (execvp(options[0], options) == -1) {
        perror("execvp failed");
        exit(errno);
    }
    
    return 0;
}

char* get_tar_sys_command_for(char* tar_type) {
    if (strcmp(tar_type, LAYER_FTYPE_TAR) == 0) {
        return UNARCHIVE_TAR;
    } else if (strcmp(tar_type, LAYER_FTYPE_TAR_GZIP) == 0) {
        return UNARCHIVE_TAR_GZIP;
    }
    return NULL;
}
