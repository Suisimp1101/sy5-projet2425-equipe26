#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <dirent.h>
#include "utilities.h"

#define BUFFER_SIZE 4096

char* prev_dir = NULL;  //variable utilisée pour stocker le chemin du répertoire précédent

/* COMMANDES INTERNES */

/*Fonction ftype : affiche le type de fichier référencé par pathname et renvoie 0 ou 1 en cas d'erreur*/
int ftype_fsh(char* pathname){
    struct stat info;
    if (lstat(pathname,&info) == -1){ /*En cas d'erreur*/
        perror("lstat");
        return 1;
    }
    switch(info.st_mode & __S_IFMT){ /*Vérifie le type de fichier et affiche en fonction*/
        case __S_IFDIR : write(STDOUT_FILENO,"directory",strlen("directory"));         break;
        case __S_IFREG : write(STDOUT_FILENO,"regular file",strlen("regular file"));   break;
        case __S_IFLNK : write(STDOUT_FILENO,"symbolic link",strlen("symbolic link")); break;
        case __S_IFIFO: write(STDOUT_FILENO,"named pipe",strlen("named pipe"));        break;
        default : write(STDOUT_FILENO,"other",strlen("other"));                        break;
    }
    write(STDOUT_FILENO,"\n",1); /*Retour à la ligne*/
    return 0;
}

/*fonction cd : permet de changer de répertoire courant selon le paramètre indiqué*/
int cd_fsh(char* pathname){
    char buffer[BUFFER_SIZE];
    char *tmp = (char *) malloc(strlen(getcwd(buffer, BUFFER_SIZE)) + 1);
    strcpy(tmp, getcwd(buffer, BUFFER_SIZE));

    if (pathname == NULL) {     //cas où la commande cd n'a pas d'arguments
        free(prev_dir);
        prev_dir = tmp;         //stocke le répertoire actuel dans la variable prev_dir en tant que répertoire précédent
        chdir(getenv("HOME"));  //change de répertoire vers celui de $HOME
        return 0;
    } else if (chdir(pathname) == 0) {      //cas où il y a un argument
        free(prev_dir);
        prev_dir = tmp;
        return 0;
    } else if (strcmp(pathname, "-") == 0 && prev_dir != NULL) {    //cas où l'argument est "-" et qu'il y a un répertoire précédent
        chdir(prev_dir);        //change de répertoire vers le répertoire stocké dans la variable prev_dir
        free(prev_dir);
        prev_dir = tmp;
        return 0;
    } else {        //cas où le chemin en paramètre n'existe pas : renvoie une erreur
        free(tmp);
        perror(pathname);
        return 1;
    }
}

/*Fonction pwd : affiche le chemin absolu du répertoire courant*/
int pwd_fsh() {
    char buffer[BUFFER_SIZE];
    if (getcwd(buffer, BUFFER_SIZE) == NULL) {
        perror("pwd");
        write(STDERR_FILENO, "\n", 1);
        return 1;
    }
    write(STDOUT_FILENO, buffer, strlen(buffer));
    write(STDOUT_FILENO, "\n", 1);
    return 0;
}


int exit_fsh(int val){
    _exit(val);
    return 0; /*Jamais atteint*/
}

/* FOR */

/*for_fsh file rep cmd_line applique cmd_line à tout le répertoire rep selon son indicateur file puis renvoie 0 en cas de réussite ou son nombre d'échecs*/
int for_fsh (char* file, char* rep, char* cmd_line){
    if (!file || !rep || !cmd_line) return 1;

    char* searchfile = malloc(strlen(file) + 2);
    if (!searchfile) {
        perror("malloc");
        return 1;
    }
    sprintf(searchfile, "$%s", file);

    DIR *d = opendir(rep);
    if (d == NULL){     /*cas où l'ouverture du dossier n'a pas marché*/
        perror("opendir");
        free(searchfile);
        return 1;
    }
    struct dirent *curr_file;
    int compt = 0;
    while ((curr_file = readdir(d)) != NULL){
        if (curr_file->d_name[0]!='.'){  /*Si ce n'est pas un fichier caché*/
            char* full_path = malloc(strlen(rep) + strlen(curr_file->d_name) + 2); /* rep/ + d_name + \0 */
            if (!full_path) {
                perror("malloc");
                continue;
            }
            sprintf(full_path, "%s/%s", rep, curr_file->d_name);
            
            char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  /*Remplace toutes les occurrences de "$file" par le chemin relatif complet*/
            free(full_path);
            if (!modified_cmd) {
                perror("replaceAllOccurrences");
                continue;
            }
            compt += commandfinder(modified_cmd); /*applique la nouvelle commande*/
            free(modified_cmd);
        }
    }
    free(searchfile);
    closedir(d);
    return compt;
}