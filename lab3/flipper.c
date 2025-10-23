#include<dirent.h>
#include<stdlib.h>
#include<stdio.h>
#include<sys/stat.h>
#include<string.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        return 1;
    }
    
    DIR *dir;
    struct dirent *ent;
    struct stat st;

    if (stat(argv[1], &st) != 0 || !S_ISDIR(st.st_mode)) {
        printf("First argument is not a directory\n");
        return 1;
    }

    if (stat(argv[2], &st) != 0) {
        if (mkdir(argv[2], 0777) != 0) {
            printf("Could not create destination directory\n");
            return 1;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        printf("Destination path exists and is not a directory\n");
        return 1;
    }
    
    stat(argv[1], &st);
    dir = opendir(argv[1]);

    while ((ent = readdir (dir)) != NULL) {
        size_t filepath_len = strlen(argv[1]) + 1 + strlen(ent->d_name) + 1;
        char *filepath = (char *)malloc(filepath_len);
        snprintf(filepath, filepath_len, "%s/%s", argv[1], ent->d_name);
        if (stat(filepath, &st) == 0 && !S_ISDIR(st.st_mode)) {
            FILE *file = fopen(filepath, "r");
            size_t new_filepath_len = strlen(argv[2]) + 1 + strlen(ent->d_name) + 1;
            char *new_filepath = (char *)malloc(new_filepath_len);
            snprintf(new_filepath, new_filepath_len, "%s/%s", argv[2], ent->d_name);
            FILE *new_file = fopen(new_filepath, "w");
            if (file && new_file) {
                char *buffer = (char *)malloc(st.st_size);
                int i = 0;
                while (!feof(file)) {
                    fread(&buffer[i], 1, 1, file);
                    i++;
                    if (buffer[i - 1] == '\n' || feof(file)) {
                        if (buffer[i - 1] == '\n') {
                            i--;
                        }
                        for (; i > 0; i--) {
                            fwrite(&buffer[i - 1], 1, 1, new_file);
                        }
                        if (!feof(file)) {
                            fwrite("\n", 1, 1, new_file);
                        }
                    }
                }
                free(buffer);
                fclose(new_file);
                fclose(file);
            }
            free(new_filepath);
        }
        free(filepath);
    }
    closedir (dir);
    return 0;
}