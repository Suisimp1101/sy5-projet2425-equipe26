#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include "commands.h"
#include "signals.h"
#include <signal.h>

#define BUFFER_SIZE 4096
#define PROMPT_MAX_LENGTH 30

int last_exit_code = 0;
volatile sig_atomic_t SIG; //Dernier signal capté


/*revstr str renverse le sens d'une chaîne de caractères str*/
char* revstr(char *str)  
{  
    int i, len, temp;  
    len = strlen(str);
       
    for (i = 0; i < len/2; i++)  /*On inverse les caractères entre le début et la fin donc on ne regarde que la moitié de la chaîne*/
    {   
        temp = str[i];  
        str[i] = str[len - i - 1];  
        str[len - i - 1] = temp;  
    }  
    return str;
}  



/*revstr str renverse le sens d'une chaîne de caractères str*/
char* revstr(char *str)  
{  
    int i, len, temp;  
    len = strlen(str);
       
    for (i = 0; i < len/2; i++)  /*On inverse les caractères entre le début et la fin donc on ne regarde que la moitié de la chaîne*/
    {   
        temp = str[i];  
        str[i] = str[len - i - 1];  
        str[len - i - 1] = temp;  
    }  
    return str;
}  


/*concatCommand commands replace index renvoie la ligne de commande concaténée selon commands en remplacant l'indice index par replace*/
char* concatCommand(char** commands , char* replace , int index, char* rep){
    int n = 0; /*Compteur pour la taille du malloc*/
    int i = 0;
    while(commands[i]!=NULL){ /*Compte la taille de la commande pour le malloc*/
        if(i!=index){
            n= n+strlen(commands[i]);
        }
        n++;
        i++;
    }
    char* res = malloc(sizeof(char)*(1+n+strlen(replace)+strlen(rep)));
    *res = '\0';
    i = 0;
    while(commands[i]!=NULL){ /*Crée la commande*/
        if(i==index){
            res = strcat(res,rep);
            res = strcat(res,"/");
            res = strcat(res,replace);
        } else {
            res = strcat(res,commands[i]);
        }
        res = strcat(res," ");
        i++;
    }
    return(res);
}

/*stringSeparator s sep sépare la chaîne de caractère s selon le premier caractère de sep puis renvoie une array de cette séparation*/
char** stringSeparator (char* s,const char* sep){
    int n = 0; /*Compteur de separateurs pour connaitre la taille du tableau renvoyé*/
    for(size_t i = 0 ; i<strlen(s); i++){
        if (*(s+i) == *sep){n++;}
    }
    char** res = malloc(sizeof(char*)*(n+2)); /*Il y a un mot de plus que de séparateurs et on termine l'array par un NULL supplémentaire*/
    char *strsep = strtok(s, sep); /*Permet de séparer la chaîne de caractères s selon les caractères de sep*/
    for(int i = 0; i<=n ; i++){ /*Rempli l'array à renvoyer*/
        res[i] = strsep;
        strsep = strtok(NULL, sep);
    }
    res[n+1] = NULL; /*Permet les boucles while*/
    return res;
}

/*Fonction replaceAllOccurences str to_replace replacement : remplace toutes les occurences de to_replace dans str par replaceament*/
char* replaceAllOccurrences(const char* str, const char* to_replace, const char* replacement) {
    size_t len_str = strlen(str);
    size_t len_to_replace = strlen(to_replace);
    size_t len_replacement = strlen(replacement);


    /*Compte les occurrences de to_replace*/
    int count = 0;
    const char* tmp = str;
    while ((tmp = strstr(tmp, to_replace)) != NULL) {
        count++;
        tmp += len_to_replace;
    }


    /*Calcule la taille de la nouvelle chaîne*/
    size_t new_len = len_str + count * (len_replacement - len_to_replace) + 1;
    char* result = malloc(new_len);
    if (!result) return NULL;


    /*Remplace les occurrences*/
    char* dest = result;
    const char* src = str;
    while ((tmp = strstr(src, to_replace)) != NULL) {
        size_t len_front = tmp - src;
        strncpy(dest, src, len_front);
        dest += len_front;
        strcpy(dest, replacement);
        dest += len_replacement;
        src = tmp + len_to_replace;
    }
    strcpy(dest, src); /*Copie la fin de la chaîne*/
    return result;
}

/*Fonction get_code_length code : renvoie le nombre de chiffres dans code*/
int get_code_length(int code) {
    if (code == 0) {
        return 1; // Le code de retour 0 a 1 chiffre
    }

    int length = 0;
    while (code != 0) {
        code /= 10;
        length++;
    }
    return length;
}

/*Fonction format_prompt formatted_prompt : Met en forme formatted_prompt selon les indications des consignes*/
char *format_prompt(int last_exit_code) {
    char *formatted_prompt = malloc(PROMPT_MAX_LENGTH + BUFFER_SIZE);
    if(formatted_prompt == NULL){
    	perror("malloc");
	    return NULL;
    }
    char cwd[BUFFER_SIZE];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        free(formatted_prompt);
	    return NULL;
    }
    // Changement de la couleur en fonction du code de retour
    const char *status_color = (last_exit_code == 0) ? "\033[32m" : "\033[91m";

    //Calcul de la longueur du last_exit_code
    int code_length = get_code_length(last_exit_code);

    char status[code_length + 1];
    if(SIG!=0){
        snprintf(status, 4*sizeof(char), "%s", "SIG");
    } else {
        snprintf(status, sizeof(status), "%d", last_exit_code);
    }
    // Troncature du répertoire courant
    char truncated_cwd[BUFFER_SIZE];
    size_t cwd_length = strlen(cwd);
    size_t available_size = PROMPT_MAX_LENGTH - code_length - 4;
    if (cwd_length > available_size) { // "[0]" ou "[1544545]", et "$ "
        snprintf(truncated_cwd, sizeof(truncated_cwd), "...%s", cwd + cwd_length - available_size + 3); // pour les "..."
    } else {
        snprintf(truncated_cwd, sizeof(truncated_cwd), "%s", cwd);
    }
    // Construction du prompt formaté
    snprintf(
            formatted_prompt,
            PROMPT_MAX_LENGTH + BUFFER_SIZE,
            "\001%s\002[%s]\001\033[34m\002%s\001\033[00m\002$ ",
            status_color,
            status,
            truncated_cwd
    );
    return formatted_prompt;
}

/*Fonction permettant de déterminer si un fichier comporte l'extension ext et qui est utilisée dans aux_for*/
int get_ext(char* filepath, char* ext){
    char** res = stringSeparator(filepath,".");
    int i = 0;      /*dernier élément du tableau (supposément l'extension)*/
    while(res[i+1] != NULL){
        i++;
    }
    if(strcmp(res[i],ext) == 0){
        free(res);
        return 0;
    }else{
        free(res);
        return 1;
    }
}

/*Fonction permettant de déterminer si un fichier est du type indiqué par le paramètre type et qui est utilisée dans aux_for et for_fsh*/
int is_type(char* filepath, char *type){
    struct stat info;  

    if (lstat(filepath,&info) == -1){ /*En cas d'erreur*/
        perror("lstat");
        return 1;
    }
    switch(info.st_mode & __S_IFMT){ /*Vérifie le type de fichier*/
        case __S_IFDIR :  if(strcmp(type,"d") == 0) { return 0;} 
                        else{return 1;}         
        case __S_IFREG :  if(strcmp(type,"f") == 0) { return 0;} 
                        else{return 1;}
        case __S_IFLNK :  if(strcmp(type,"l") == 0) { return 0;} 
                        else{return 1;}
        case __S_IFIFO:   if(strcmp(type,"p") == 0) { return 0;} 
                        else{return 1;}
        default : perror("is_type"); 
                    return 1;
    }
}

/*Fonction contains_redirection commands : renvoie 1 si commands contient une redirection*/
int contains_redirection(char **commands) {
    int inside_braces = 0; // Variable pour suivre si on est dans des accolades
    for (int i = 0; commands[i] != NULL; i++) {
        if (strcmp(commands[i], "{") == 0) {
            inside_braces++; // Entrée dans un bloc d'accolades
        } else if (strcmp(commands[i], "}") == 0) {
            if (inside_braces > 0) {
                inside_braces--; // Sortie d'un bloc d'accolades
            }
        } else if (inside_braces == 0) {
            // Vérifie les redirections seulement si on est en dehors des accolades
            if (strcmp(commands[i], "<") == 0 ||
                strcmp(commands[i], ">") == 0 ||
                strcmp(commands[i], ">|") == 0 ||
                strcmp(commands[i], ">>") == 0 ||
                strcmp(commands[i], "2>") == 0 ||
                strcmp(commands[i], "2>|") == 0 ||
                strcmp(commands[i], "2>>") == 0) {
                return 1;
            }
        }
    }

    return 0; // Aucune redirection trouvée ou toutes étaient entre accolades
}

/* Fonction contains_pipeline commands : renvoie 1 si commands contient une pipeline */
int contains_pipeline(char **commands){
    
    for (int i = 0; commands[i] != NULL; i++) {
       if(strcmp(commands[i],"|")==0){
        return 1;
       }
    }

   return 0;
}

/*Fonction remove_substring : renvoie le contenu de str situé après to_remove */
char *remove_substring(const char *to_remove, const char *str) {

    const char *pos = strstr(str, to_remove); /* Trouve la position de la sous-chaîne à retirer */
    
    if (pos == NULL) {
        char *result = malloc(strlen(str) + 1); /* Si to_remove n'est pas trouvé, retourne une copie de str */
        if (result != NULL) {
            strcpy(result, str);
        }
        return result;
    }

    pos += strlen(to_remove); /* Avancer le pointeur après to_remove */

    char *result = malloc(strlen(pos) + 1); /* Mémoire pour le reste de la chaîne +1 pour le '\0' */
    if (result != NULL) {
        strcpy(result, pos); /* Copie uniquement la suite après to_remove */
    }

    return result;
}

/*Fonction handle_redirections commands : redirige les entrées et sorties en fonction de commands puis renvoie 0 si on peut exécuter*/
int handle_redirections(char **commands) {
    for (int i = 0; commands[i] != NULL; i++) {
        /*Redirection d'entrée : CMD < FIC*/
        if (strcmp(commands[i], "<") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection d'entrée sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_RDONLY);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDIN_FILENO);/*Redirige l'entrée*/
            close(fd);
            commands[i] = NULL;/*Supprime le reste pour execvp*/
        }
        /*Redirection de sortie sans écrasement : CMD > FIC*/
        else if (strcmp(commands[i], ">") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection de sortie sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_WRONLY | O_CREAT | O_EXCL, 0666);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDOUT_FILENO);/*Redirige la sortie*/
            close(fd);
            commands[i] = NULL;
        }
        /*Redirection de sortie avec écrasement forcé : CMD >| FIC*/
        else if (strcmp(commands[i], ">|") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection de sortie avec écrasement sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDOUT_FILENO);/*Redirige la sortie*/
            close(fd);
            commands[i] = NULL;
        }
        /*Redirection de sortie en concaténation : CMD >> FIC*/
        else if (strcmp(commands[i], ">>") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection de sortie en concaténation sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_WRONLY | O_CREAT | O_APPEND, 0666);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDOUT_FILENO);/*Redirige la sortie*/
            close(fd);
            commands[i] = NULL;
        }
        /*Redirection d'erreur sans écrasement : CMD 2> FIC*/
        else if (strcmp(commands[i], "2>") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection d'erreur sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_WRONLY | O_CREAT | O_EXCL, 0666);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDERR_FILENO);/*Redirige l'erreur*/
            close(fd);
            commands[i] = NULL;
        }
        /*Redirection d'erreur avec écrasement forcé : CMD 2>| FIC*/
        else if (strcmp(commands[i], "2>|") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection d'erreur avec écrasement sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDERR_FILENO);/*Redirige l'erreur*/
            close(fd);
            commands[i] = NULL;
        }
        /*Redirection d'erreur en concaténation : CMD 2>> FIC*/
        else if (strcmp(commands[i], "2>>") == 0) {
            if (commands[i + 1] == NULL) {/*Vérifie si le fichier est spécifié*/
                fprintf(stderr, "Erreur : redirection d'erreur en concaténation sans fichier.\n");
                return -1;
            }
            int fd = open(commands[i + 1], O_WRONLY | O_CREAT | O_APPEND, 0666);
            if (fd == -1) {
                perror("open");
                return -1;
            }
            dup2(fd, STDERR_FILENO);/*Redirige l'erreur*/
            close(fd);
            commands[i] = NULL;
        }
    }
    return 0;/*Tout est correct, prêt à exécuter la commande*/
}