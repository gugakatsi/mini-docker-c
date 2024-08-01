#include "archive-utils.h"
#include "docker-registry-env.h"
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

// Function to ensure a directory exists
void ensure_directory_exists(const char *dir) {
    // struct stat st;
    // if (stat(dir, &st) != 0) {
    //     if (mkdir(dir, 0755) != 0) {
    //         perror("Error creating directory");
    //         exit(EXIT_FAILURE);
    //     }
    // } else if (!S_ISDIR(st.st_mode)) {
    //     fprintf(stderr, "%s is not a directory\n", dir);
    //     exit(EXIT_FAILURE);
    // }
}

int untar_uncompress_into(const char *tar_filename, const char *tar_type, const char *dir) {
    // Ensure the directory exists
    ensure_directory_exists(dir);

    // Make a copy of tar_type because strtok modifies the string
    char *sys_command = strdup(tar_type);
    if (sys_command == NULL) {
        perror("strdup failed");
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

    // Ensure there is space for the options
    if (i + 3 >= sizeof(options) / sizeof(options[0])) {
        fprintf(stderr, "Too many options\n");
        free(sys_command);
        return -1;
    }

    // Append "-C" and the target directory to options
    options[i++] = "-C";
    options[i++] = (char *)dir; // Directory to extract into
    options[i++] = tar_filename; // Tar file name
    options[i] = NULL; // Null-terminate the array

    // Construct the command string for printing
    char cmd_str[1024];
    size_t cmd_str_len = 0;
    for (int j = 0; j < i; j++) {
        cmd_str_len += snprintf(cmd_str + cmd_str_len, sizeof(cmd_str) - cmd_str_len, "%s ", options[j]);
    }
    cmd_str[cmd_str_len - 1] = '\0'; // Remove the trailing space

    // Print the constructed command
    printf("Executing command: %s\n", cmd_str);

    // Fork a new process to execute the command
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork failed");
        free(sys_command);
        return -1;
    } else if (pid == 0) {
        // Child process: execute the command
        if (execvp(options[0], options) == -1) {
            perror("execvp failed");
            exit(errno);
        }
    } else {
        // Parent process: wait for the child to finish
        int status;
        waitpid(pid, &status, 0);
        if (status != 0) {
            fprintf(stderr, "Command failed with status %d\n", status);
            free(sys_command);
            return -1;
        }
    }

    printf("Untarred successfully %s into %s\n", tar_filename, dir);

    free(sys_command);
    return 0;
}

char* get_tar_sys_command_for(char* tar_type) {
    if (strcmp(tar_type, LAYER_FTYPE_TAR) == 0) {
        return UNARCHIVE_TAR;
    } else if (strcmp(tar_type, LAYER_FTYPE_TAR_GZ) == 0) {
        return UNARCHIVE_TAR_GZIP;
    }
    return NULL;
}