#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int main(){
    printf("Hello world !\n");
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