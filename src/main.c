#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <dirent.h>

#define BUFFER_SIZE 4096
#define PROMPT_MAX_LENGTH 30
#define MAX_PATH 0

int last_exit_code = 0;
char* prev_dir = NULL;  //variable utilisée pour stocker le chemin du répertoire précédent

char* concatCommand(char** commands , char* replace , int index, char* rep); /*Déclaration des fonctions*/
char** stringSeparator (char* s,const char* sep);
void format_prompt(char *formatted_prompt);
int ftype_fsh(char* pathname);
int cd_fsh(char* pathname);
int pwd_fsh();
int exit_fsh(int val);
int for_fsh (char* file, char* rep, char* cmd_line);
int commandfinder (char* str);

/* UTILITAIRES */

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

/*Fonction format_prompt : Met en forme le prompt selon les indications des consignes*/
void format_prompt(char *formatted_prompt) {
    char cwd[BUFFER_SIZE];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        return;
    }
    // Changement de la couleur en fonction du code de retour
    const char *status_color = (last_exit_code == 0) ? "\033[32m" : "\033[91m";

    //Calcul de la longueur du last_exit_code
    int code_length = snprintf(NULL, 0, "%d", last_exit_code);

    char status[code_length + 1];
    snprintf(status, sizeof(status), "%d", last_exit_code);
    // Troncature du répertoire courant
    char truncated_cwd[BUFFER_SIZE];
    size_t cwd_length = strlen(cwd);
    if (cwd_length > (size_t)(PROMPT_MAX_LENGTH - code_length + 4)) { // "[0]" ou "[1544545]", et "$ "
        snprintf(truncated_cwd, sizeof(truncated_cwd), "...%s", cwd + cwd_length - (PROMPT_MAX_LENGTH - 8)); // pour les "..."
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
}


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
    char* copy = malloc(sizeof(char)*strlen(cmd_line)); /*Copie pour continuer à utiliser cmd_line*/
    copy = strcpy(copy,cmd_line);
    char** search = stringSeparator(copy," ");
    char* searchfile = malloc(sizeof(char)*(strlen(rep)+1)); /*Exemple d'élement à remplacer*/
    *searchfile = '\0';
    searchfile = strcat(searchfile,"$");
    searchfile = strcat(searchfile,file);
    int i=0;
    while(strcmp(search[i],searchfile)!=0 && search[i]!=NULL){ /*Trouve l'indice à remplacer ou -1 si il ne s'y trouve pas (permet de gagner du temps)*/
        if(search[i+1]==NULL){i=-1;break;}
        i++;
    }
    DIR *d = opendir(rep);
    if (d == NULL){     /*cas où l'ouverture du dossier n'a pas marché*/
        perror("opendir");
        return 1;
    }
    struct dirent *curr_file;
    int compt = 0;
    while((curr_file = readdir(d)) != NULL){
        if(*(curr_file->d_name)!='.'){  /*Si ce n'est pas un fichier caché*/
            if(i==-1){ /*Si on a rien à remplacer*/
                compt = compt + commandfinder(strcpy(copy,cmd_line));
            } else {
                compt = compt + commandfinder(concatCommand(search,curr_file->d_name,i,rep)); /*Crée la nouvelle commande (remplacée) et l'applique*/
            }
        }
    }
    closedir(d);
    return compt;
}

/* GESTION D'ENTREE */

/*commandfinder str interprète l'entrée str saisi par l'utilisateur et appelle la fonction correspondante
ou affiche une erreur puis renvoie l'entier correspondant au résultat*/
int commandfinder (char* str){
    char** commands = stringSeparator(str," "); /*Sépare tout les mots de l'entrée str*/
    if(commands[0]==NULL){ /*Si l'entrée est composée d'espace alors on ne change rien (on considère l'entrée comme vide)*/
        free(commands);
        return last_exit_code;
    }
    if(strcmp(commands[0],"ftype")==0){ /*On entre la commande ftype*/
        if(commands[1]==NULL){ /*Il n y a pas de deuxième mot*/
            write(STDOUT_FILENO, "Manque d'arguments\n", 19);
            free(commands);
            return 1;
        }else if(commands[2]!=NULL){ /*Il y a plus de mots que demandé*/
            write(STDOUT_FILENO, "Trop d'arguments\n", 17);
            free(commands);
            return 1;
        }
        int result = ftype_fsh(commands[1]);
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return result;
    }

    else if(strcmp(commands[0],"cd")==0){ /*On entre la commande cd*/
        if(commands[1]!=NULL && commands[2]!=NULL){
            write(STDOUT_FILENO, "Trop d'arguments\n", 17);
            free(commands);
            return 1;
        }
        int result = cd_fsh(commands[1]);
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return result;
    }

    else if(strcmp(commands[0],"pwd")==0){ /*On entre la commande pwd*/
        if(commands[1]!=NULL){
            write(STDOUT_FILENO, "Trop d'arguments\n", 17);
            free(commands);
            return 1;
        }
        return pwd_fsh();int result = pwd_fsh();
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return result;
    }

    else if(strcmp(commands[0],"exit")==0){ /*On entre la commande exit*/
        if(commands[1]!=NULL){
            if(commands[2]!=NULL){
                write(STDOUT_FILENO, "Trop d'arguments\n", 17);
                free(commands);
                return 1;
            } else if(strcmp(commands[1],"0")!=0 && atoi(commands[1])==0){ /*On entre un argument qui n'est pas un entier*/
                write(STDOUT_FILENO, "Mauvais argument\n", 17);
                free(commands);
                return 1;
            } else {
                exit_fsh(atoi(commands[1])); /*On appelle exit avec un argument*/
            }
        }
        int result = exit_fsh(last_exit_code);  /*Appelle exit sans argument*/
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return result;
    }

    else if(strcmp(commands[0],"for")==0){ /*On entre la commande for*/
        int i=0;
        while(commands[i+1]!=NULL){i++;} /*Permet d'avoir l'index du dernier mot de l'entrée str*/
        if(commands[1]==NULL || strlen(commands[1])!=1 || commands[2]==NULL || strcmp(commands[2],"in")!=0 ||
           commands[3]==NULL || commands[4]==NULL || strcmp(commands[4],"{")!=0 ||
           commands[5]==NULL || commands[6]==NULL || strcmp(commands[i],"}")!=0) { /*Vérification de l'écriture correcte de la commande for*/
            write(STDOUT_FILENO, "Commande introuvable\n", 21);
            free(commands);
            return 1;
        }

        i = 5; /*Premier élément de la boucle*/
        int n = 0; /*Compteur de la taille pour malloc*/
        while(commands[i+1]!=NULL){ /*Calcule la taille de malloc*/
            n = n + strlen(commands[i]) + 1;
            i++;
        }
        char* loopbody = malloc(sizeof(char)*n); /*Va stocker le contenu du corps de la boucle*/
        *loopbody = '\0';
        i=5;
        while(commands[i+1]!=NULL){
            loopbody = strcat(loopbody,commands[i]); /*Prend chaque élement puis un espace*/
            loopbody = strcat(loopbody," ");
            i++;
        }
        int result = for_fsh(commands[1], commands[3], loopbody);
        free(commands);  /*Libère la mémoire allouée pour commands*/
        free(loopbody);  /*Libère la mémoire allouée pour loopbody*/
        return result;
    }
    else{
        switch(fork()){ /*On duplique le processus courant pour utiliser execvp*/
            case -1 : perror("fork");
                free(commands);
                return 1; /*Cas d'erreur de fork*/
            case 0 : int st = execvp(commands[0], commands); /*Processus fils : execvp prend le contrôle du processus ou renvoie -1 en cas d'echec*/
                if(st == -1){ /*En cas d'échec , termine le processus*/
                    perror("execvp");
                    free(commands);
                    exit_fsh(1);
                }
                break;
            default : /*Processus père*/
                int status;
                wait(&status); /*Attend que son processus enfant finisse avant de continuer*/
                free(commands);
                return(WEXITSTATUS(status));
        }
    }
    free(commands);
    return last_exit_code; /*Jamais atteint , permet d'alléger les warnings*/
}


/* BOUCLE MAIN */

int main() {
    rl_outstream = stderr;
    char formatted_prompt[PROMPT_MAX_LENGTH]; /*Prompt à afficher*/

    while (1) {
        format_prompt(formatted_prompt); /*Modification du prompt pour être bien affiché*/
        char *input = readline(formatted_prompt); /*Demande d'input et affichage du prompt*/
        add_history(input); /*Ajout de l'input dans l'historique pour pouvoir utiliser les flèches*/
        if(input == NULL){exit_fsh(last_exit_code);} /*Vérification du CTRL+D*/
        last_exit_code = commandfinder(input); /*Gestion de l'input*/
        free(input); /* Libération de la mémoire allouée par readline */
    }

    return last_exit_code;
}