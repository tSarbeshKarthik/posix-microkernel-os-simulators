#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char *argv[]) {
    int fd, idx = 0, line_no = 0, matches = 0;
    char ch, line[1024];

    if (argc < 3) {
        printf("Usage: ./mygrep [option -c/-v/-n] <pattern> <filename>\n");
        exit(1);
    }

    // Set up options based on arguments count
    char *opt = (argc == 4) ? argv[1] : "";
    char *pattern = (argc == 4) ? argv[2] : argv[1];
    char *filename = (argc == 4) ? argv[3] : argv[2];

    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        perror("Error opening file");
        exit(1);
    }

    // Process character-by-character
    while (read(fd, &ch, 1) > 0) {
        if (ch != '\n') {
            line[idx++] = ch;
        } else {
            line[idx] = '\0';
            line_no++;

            int found = (strstr(line, pattern) != NULL);

            if (strcmp(opt, "-v") == 0) found = !found; // invert match

            if (found) {
                matches++;
                if (strcmp(opt, "-c") != 0) { // skip printing if only counting
                    if (strcmp(opt, "-n") == 0) printf("%d:%s\n", line_no, line);
                    else printf("%s\n", line);
                }
            }
            idx = 0; // reset for next line
        }
    }

    if (strcmp(opt, "-c") == 0) {
        printf("%d\n", matches);
    }

    close(fd);
    return 0;
}
