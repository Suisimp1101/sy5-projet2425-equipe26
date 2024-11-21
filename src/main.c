#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

#define BUFFER_SIZE 4096
#define PROMPT_MAX_LENGTH 30

int last_exit_code = 0;

void format_prompt(char *formatted_prompt) {
    char cwd[BUFFER_SIZE];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        return;
    }

    size_t espace_prompt = PROMPT_MAX_LENGTH - 2;

    if (strlen(cwd) > espace_prompt) {
        snprintf(formatted_prompt, espace_prompt + 1, "...%s", cwd + strlen(cwd) - espace_prompt + 3);
    } else {
        snprintf(formatted_prompt, espace_prompt + 1, "%s", cwd);
    }
}

int pwd() {
    char buffer[BUFFER_SIZE];

    if (getcwd(buffer, BUFFER_SIZE) == NULL) {
        write(STDERR_FILENO, "pwd: ", 5);
        write(STDERR_FILENO, strerror(errno), strlen(strerror(errno)));
        write(STDERR_FILENO, "\n", 1);
        return 1;
    }

    write(STDOUT_FILENO, buffer, strlen(buffer));
    write(STDOUT_FILENO, "\n", 1);
    return 0;
}

int main() {
    char input[BUFFER_SIZE];
    char formatted_prompt[PROMPT_MAX_LENGTH + 1];
    format_prompt(formatted_prompt);

    while (1) {
        write(STDOUT_FILENO, formatted_prompt, strlen(formatted_prompt));
        write(STDOUT_FILENO, "$ ", 2);

        ssize_t bytes_read = read(STDIN_FILENO, input, BUFFER_SIZE - 1);
        if (bytes_read <= 0) {
            break;
        }

        input[bytes_read] = '\0';
        if (input[bytes_read - 1] == '\n') {
            input[bytes_read - 1] = '\0';
        }

        if (strcmp(input, "pwd") == 0) {
            pwd();
        }
    }

    return 0;
}

int ftype(char* pathname){
    struct stat info;
    if (lstat(pathname,&info) == -1){return 0;}
    switch(info.st_mode & __S_IFMT){
        case __S_IFDIR : printf("directory");      break;
        case __S_IFREG : printf("regular file");   break;
        case __S_IFLNK : printf("symbolic link");  break;
        case __S_IFIFO: printf("named pipe");      break;
        default : printf("other");                 break;
    }
    return 1;
}