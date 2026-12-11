#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

void list_dir(char *path, int mode) {
    DIR *dir = opendir(path);
    struct dirent *entry;

    if (dir == NULL) {
        perror("Error opening directory");
        return;
    }

    if (mode == 'R') printf("\n%s:\n", path);

    while ((entry = readdir(dir)) != NULL) {
        // Skip hidden dot files for recursive mode to prevent infinite loops
        if (mode == 'R' && (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0))
            continue;

        if (mode == '1') {
            printf("%s\n", entry->d_name);
        } else {
            printf("%s  ", entry->d_name);
        }

        // Simple recursion handling for subdirectories
        if (mode == 'R' && entry->d_type == DT_DIR) {
            char subpath[1024];
            snprintf(subpath, sizeof(subpath), "%s/%s", path, entry->d_name);
            list_dir(subpath, 'R');
        }
    }

    if (mode != '1') printf("\n");
    closedir(dir);
}

int main(int argc, char *argv[]) {
    char *dir_name = ".";
    int mode = 0; // standard display

    if (argc > 1) {
        if (strcmp(argv[1], "-1") == 0) mode = '1';
        else if (strcmp(argv[1], "-R") == 0) mode = 'R';
        else dir_name = argv[1];
    }

    if (argc > 2) dir_name = argv[2]; // If format is: ./myls -1 folder

    list_dir(dir_name, mode);
    return 0;
}
