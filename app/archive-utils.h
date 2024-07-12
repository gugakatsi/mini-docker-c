#define UNARCHIVE_TAR 'tar -xvf'
#define UNARCHIVE_TAR_GZIP 'tar -xzvf'
#define LAYER_FTYPE_TAR "tar"
#define LAYER_FTYPE_TAR_GZIP "targz"

int untar_uncompress_into(char *tar_filename, char *tar_type, char *dir);

