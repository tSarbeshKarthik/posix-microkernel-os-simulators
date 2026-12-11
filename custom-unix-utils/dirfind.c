#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>

void search_in_file(char *dir_path, char *filename, char *pattern) {
    char full_path[1024];
    char ch, line[1024];
    int fd, idx = 0, found = 0;

    snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, filename);

    fd = open(full_path, O_RDONLY);
    if (fd < 0) return;

    // Read character by character
    while (read(fd, &ch, 1) > 0) {
        if (ch != '\n') {
            if (idx < (int)sizeof(line) - 1) {
                line[idx++] = ch;
            }
        } else {
            line[idx] = '\0';
            if (strstr(line, pattern) != NULL) {
                found = 1;
                break;
            }
            idx = 0; // Reset index for next line
        }
    }

    // Check last line if file doesn't end with a newline '\n'
    if (!found && idx > 0) {
        line[idx] = '\0';
        if (strstr(line, pattern) != NULL) {
            found = 1;
        }
    }

    close(fd);

    if (found) {
        printf("%s\n", filename);
    }
}

int main(int argc, char *argv[]) {
    DIR *dir;
    struct dirent *entry;
    struct stat file_stat;
    char full_path[1024];

    if (argc < 2) {
        printf("Usage: ./dirfind <pattern> [directory_path]\n");
        exit(1);
    }

    char *pattern = argv[1];
    char *dir_path = (argc >= 3) ? argv[2] : ".";

    dir = opendir(dir_path);
    if (dir == NULL) {
        perror("Error opening directory");
        exit(1);
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry->d_name);

        if (stat(full_path, &file_stat) == 0) {
            if (S_ISREG(file_stat.st_mode)) {
                search_in_file(dir_path, entry->d_name, pattern);
            }
        }
    }

    closedir(dir);
    return 0;
}
