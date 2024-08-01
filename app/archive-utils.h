#define UNARCHIVE_TAR "tar -xvf"
#define UNARCHIVE_TAR_GZIP "tar -xzvf"

int untar_uncompress_into(const char *tar_filename, const char *tar_type, const char *dir);

char* get_tar_sys_command_for(char* tar_type);