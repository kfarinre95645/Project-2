#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>

void get_permissions(mode_t mode, char permissions[10]) {
    mode_t bits[] = {S_IRUSR, S_IWUSR, S_IXUSR,
                     S_IRGRP, S_IWGRP, S_IXGRP,
                     S_IROTH, S_IWOTH, S_IXOTH};
    const char symbols[] = "rwxrwxrwx";

    for (int i = 0; i < 9; i++) {
        permissions[i] = (mode & bits[i]) ? symbols[i] : '-';
    }
    permissions[9] = '\0';
}

int list_directory(const char *path, int show_dots) {
    DIR *dir = opendir(path);
    if (dir == NULL) {
        return 1;
    }

    if (show_dots) {
        printf("[[%s]]\n", path);
    }

    struct dirent *entry;
    int result = 0;

    while (1) {
        errno = 0;
        entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                result = 1;
            }
            break;
        }

        if (!show_dots && (strcmp(entry->d_name, ".") == 0 ||
                           strcmp(entry->d_name, "..") == 0)) {
            continue;
        }

        size_t length = strlen(path) + strlen(entry->d_name) + 2;
        char *full_path = malloc(length);
        if (full_path == NULL) {
            result = 1;
            break;
        }

        snprintf(full_path, length, "%s/%s", path, entry->d_name);

        struct stat info;
        if (stat(full_path, &info) == -1) {
            free(full_path);
            result = 1;
            break;
        }
        free(full_path);

        char permissions[10];
        get_permissions(info.st_mode, permissions);

        printf("%s %s %8lld %s\n",
               S_ISDIR(info.st_mode) ? "[DIR]" : "[FILE]",
               permissions, (long long)info.st_size, entry->d_name);
    }

    if (closedir(dir) == -1) {
        result = 1;
    }
    return result;
}

int main(int argc, char *argv[]) {
    int result;

    if (argc == 1) {
        result = list_directory(".", 0);
    } else if (argc == 2) {
        result = list_directory(argv[1], 1);
        if (result == 0) {
            printf("\nListing: current directory\n");
            result = list_directory(".", 0);
        }
    } else {
        result = 1;
    }

    if (result != 0) {
        fprintf(stderr, "tumls: cannot open directory\n");
        return 1;
    }
    return 0;
}
