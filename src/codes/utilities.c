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
#include <signal.h>

#define BUFFER_SIZE 4096
#define PROMPT_MAX_LENGTH 30

int last_exit_code = 0;
volatile sig_atomic_t SIG;
int isChild = 0;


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
        return 0;
    }else{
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
   for (int i = 0; commands[i] != NULL; i++) {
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
   return 0;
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

/* GESTION D'ENTREE */

/*commandfinder str interprète l'entrée str saisi par l'utilisateur et appelle la fonction correspondante
ou affiche une erreur puis renvoie l'entier correspondant au résultat*/
int commandfinder (char* str){
    char** commands = stringSeparator(str," "); /*Sépare tout les mots de l'entrée str*/
    if(commands[0]==NULL){ /*Si l'entrée est composée d'espace alors on ne change rien (on considère l'entrée comme vide)*/
        free(commands);
        return last_exit_code;
    }
    SIG = 0;
    if (contains_redirection(commands)) {
        if(handle_redirections(commands)==-1){return 1;}
    }
    if(strcmp(commands[0],"if")==0){ /*On entre la commande if*/
        last_exit_code = if_fsh(commands); /*Gère toute la syntaxe et le résultat de la commande*/
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return last_exit_code;
    }

    if(strcmp(commands[0],"ftype")==0){ /*On entre la commande ftype*/
        if(commands[1]==NULL){ /*Il n y a pas de deuxième mot*/
            errno = EINVAL; /* Argument invalide */
            perror("ftype");
            free(commands);
            last_exit_code = 1;
            return 1;
        }else if(commands[2]!=NULL){ /*Il y a plus de mots que demandé*/
            errno = E2BIG; /* Trop d'arguments */
            perror("ftype");
            last_exit_code = 1;
            free(commands);
            return 1;
        }
        last_exit_code = ftype_fsh(commands[1]);
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return last_exit_code;
    }

    else if(strcmp(commands[0],"cd")==0){ /*On entre la commande cd*/
        if(commands[1]!=NULL && commands[2]!=NULL){
            errno = E2BIG; /* Trop d'arguments */
            perror("cd");
            free(commands);
            last_exit_code = 1;
            return 1;
        }
        last_exit_code = cd_fsh(commands[1]);
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return last_exit_code;
    }

    else if(strcmp(commands[0],"pwd")==0){ /*On entre la commande pwd*/
        if(commands[1]!=NULL){
            errno = EINVAL; /* Argument invalide */
            perror("pwd");
            free(commands);
            last_exit_code = 1;
            return 1;
        }
        last_exit_code = pwd_fsh();
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return last_exit_code;
    }

    else if(strcmp(commands[0],"exit")==0){ /*On entre la commande exit*/
        if(commands[1]!=NULL){
            if(commands[2]!=NULL){
                errno = E2BIG; /* Trop d'arguments */
                perror("exit");
                free(commands);
                last_exit_code = 1;
                return 1;
            } else if(strcmp(commands[1],"0")!=0 && atoi(commands[1])==0){ /*On entre un argument qui n'est pas un entier*/
                errno = EINVAL; /* Argument invalide */
                perror("exit");
                free(commands);
                last_exit_code = 1;
                return 1;
            } else {
                last_exit_code = exit_fsh(atoi(commands[1])); /*On appelle exit avec un argument*/
                free(commands);  /*Libère la mémoire allouée pour commands*/
                return last_exit_code; /*Normalement jamais atteint*/
            }
        }
        last_exit_code = exit_fsh(last_exit_code);  /*Appelle exit sans argument*/
        free(commands);  /*Libère la mémoire allouée pour commands*/
        return last_exit_code; /*Normalement jamais atteint*/
    }

    else if(strcmp(commands[0],"for")==0){ /*On entre la commande for*/
        int i=0;
        int j=0; /* compteur permettant de détecter l'indice de l'occurence de la boucle for désignée par '{'*/
        while(commands[i+1]!=NULL){if(strcmp(commands[i],"{") == 0 && j == 0){j=i; i++;} else {i++;}} /*Permet d'avoir l'index du dernier mot de l'entrée str et de l'occurence de l'instruction de la boucle for (première s'il y a plusieurs occurences)*/
            if(commands[1] == NULL || strlen(commands[1]) != 1 || commands[2] == NULL || strcmp(commands[2],"in") != 0 ||   /*Vérification de l'écriture correcte de la commande for*/
                commands[3] ==NULL || j == 0 || i-j == 1){
                    write(STDOUT_FILENO, "Commande introuvable\n", 21);
                    free(commands);
                    last_exit_code = 1;
                    return 1;
            }
        int k = 4;
        while(k<j && commands[k] != NULL){         /*vérification de l'écriture correcte de la commande for avec les options s'il y en a*/
            if ((strcmp(commands[k],"-A") != 0 && strcmp(commands[k],"-r") != 0 && strcmp(commands[k],"-e") != 0 && strcmp(commands[k],"-t") != 0 && strcmp(commands[k],"-p") != 0) || 
            ((strcmp(commands[k],"-e") == 0 || strcmp(commands[k],"-t") == 0 || strcmp(commands[k],"-p") == 0) && k == j-1) || strcmp(commands[i],"}") != 0){ 
                write(STDOUT_FILENO, "Option(s) non valide(s)\n", 24);
                free(commands);
                last_exit_code = 1;
                return 1;
            }else{
                if ((strcmp(commands[k],"-e") == 0 || strcmp(commands[k],"-t") ==0 || strcmp(commands[k],"-p") == 0) && commands[k+1] != NULL) {
                    k += 2;
                }else{
                    k++;
                }
            }
            
        }
        int cpt_opt = j-3; /*Compteur du nombre d'options présents dans le for pour malloc*/
        char** options = malloc(sizeof(char*)*cpt_opt);  /*ajoute les options(s'il y en a) et des paramètres(EXT et TYPE) dans un tableau qui sera utilisé dans la fonction for_fsh*/
        int cpt = 0;
        for(int i = 4; i < j ; i++){
            options[cpt] = commands[i];
            cpt++;
        }
        options[cpt] = NULL;
        i = j; /*Premier élément de la boucle*/
        int n = 0; /*Compteur de la taille de la commande de la boucle for pour malloc*/
        while(commands[i+1] != NULL){ /*Calcule la taille de malloc*/
            n = n + strlen(commands[i]) + 1;
            i++;
        }
        char* loopbody = malloc(sizeof(char)*(n+1)); /*Va stocker le contenu du corps de la boucle*/
        *loopbody = '\0';
        i=j+1;
        while(commands[i+1] != NULL){
            loopbody = strcat(loopbody,commands[i]); /*Prend chaque élement puis un espace*/
            loopbody = strcat(loopbody," ");    
            i++;
        }
        last_exit_code = for_fsh(commands[1], commands[3], loopbody, options);
        free(options);   /*Libère la mémoire allouée pour options*/
        free(commands);  /*Libère la mémoire allouée pour commands*/
        free(loopbody);  /*Libère la mémoire allouée pour loopbody*/
        return last_exit_code;
    }
    else{
        pid_t pid = fork();
        switch(pid){ /*On duplique le processus courant pour utiliser execvp*/
            case -1 : perror("fork");
                free(commands);
                last_exit_code = 1;
                return 1; /*Cas d'erreur de fork*/
            case 0 : /*Processus fils*/
                isChild = 1;
                initSignals(); /*Le fils a un comportement différent alors on réinitie le gestionnaire*/
                int st = execvp(commands[0], commands); /*Processus fils : execvp prend le contrôle du processus ou renvoie -1 en cas d'echec*/
                if(st == -1){ /*En cas d'échec , termine le processus*/
                    perror("execvp");
                    free(commands);
                    exit_fsh(1);
                }
                break;
            default : /*Processus père*/
                newChild(pid); /*On ajoute l'enfant crée*/
                int status;
                waitpid(pid,&status,0); /*Attend que son processus enfant finisse avant de continuer*/
                killChild(pid); /*On le tue au cas où il n'a pas déjà été tué par un signal*/
                free(commands);
                if(WIFSIGNALED(status)){ /*Si le processus a été interrompu par un signal*/
                    last_exit_code = 255;
                    SIG = WTERMSIG(status); /*Prends le signal qui a terminé le processus*/
                } else if (WIFEXITED(status)){ /*Si le processus a quitté avec exit*/
                    last_exit_code = WEXITSTATUS(status); /*Prend son code retour*/
                }
                return(last_exit_code);
        }
    }
    free(commands);
    last_exit_code = 1;
    return 1; /*Jamais atteint , permet d'alléger les warnings*/
}

/* Fonction commandExecWithPipes : en prenant un input, cette fontion vérifie si il contient des pipes. Si non, elle exécute commandFiner directement.
        Si oui, elle gère les entrées et sorties, exécute la première commande puis fait un appel récursif sur la suivante (puis la suivante, etc)
 */
int commandExecWithPipes(char *input) {
    
    int saved_stdin = dup(STDIN_FILENO); /* Sauvegarde des descripteurs pour restauration après l'exécution */
    int saved_stdout = dup(STDOUT_FILENO);
    int saved_stderr = dup(STDERR_FILENO);

    char *copy = malloc(sizeof(char) * strlen(input) + 1); /* Copie de l'input */
    strcpy(copy, input);
    
    char **cmds = stringSeparator(copy," "); /* Sépare les commandes à exécuter */
    int i = 0;
    int compt = 0; /* Sert à voir si les accolades sont ouvertes ou pas pour savoir si on est dans une commande ou pas */
    int n = 0; /* Taille du malloc */
    int ibis = 0; /* Deuxième compteur qui sert lors de la réecriture de la commande */

    int pipefds[2];

    while(cmds[i] != NULL && ((compt>0) || strcmp(cmds[i],"|")!=0)) { /* Tant qu'il y a encore des mots et que le | fait partie d'une commande */
        if (strcmp(cmds[i],"{")==0) {compt++;} /* On compte les accolades ouvrantes et fermantes pour savoir si la commande est finie ou pas encore */
        if (strcmp(cmds[i],"}")==0) {compt--;} /* Trop d'accolades fermantes est une erreur de syntaxe */
        n += strlen(cmds[i]) + 1;
        i++;
    }

    char* commande = malloc (sizeof(char)*(n+1)); /* Permet de vider la chaîne à chaque passage tout en ayant la bonne taille */
    *commande = '\0';
    n = 0;
    compt = 0;

    while(cmds[ibis] != NULL && ((compt>0) || strcmp(cmds[ibis],"|")!=0)) { /* Tant qu'il y a encore des mots ou que le | fait partie d'une commande */
        if (strcmp(cmds[ibis],"{")==0) {compt++;}
        if (strcmp(cmds[ibis],"}")==0) {compt--;}
        commande = strcat(commande,cmds[ibis]); /* Ecrit la commande en ajoutant un espace entre chaque mot */
        commande = strcat(commande," ");
        ibis++;
    }

    if (!contains_pipeline(cmds)) { /* Si il n'y a pas de pipes */

        last_exit_code = commandfinder(commande); /* On exécute directement la commande sans fork */

        if (dup2(saved_stdin, STDIN_FILENO) == -1 ||
            dup2(saved_stdout, STDOUT_FILENO) == -1 ||
            dup2(saved_stderr, STDERR_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }

        free(commande);
        free(cmds); /* Deepfree */
        free(copy);
        close(saved_stdin);
        close(saved_stdout);
        close(saved_stderr);

        return last_exit_code;
    }

    if (pipe(pipefds) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    int pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {  /* Processus fils pour exécuter la commande */

        if (cmds[i + 1] != NULL) {  /* Si ce n'est pas la dernière commande, redirige la sortie vers le pipe suivant */
            if (dup2(pipefds[1], STDOUT_FILENO) == -1) {
                perror("dup2 stdout");
                exit(EXIT_FAILURE);
            }
        }

        close(pipefds[0]); /* Le processus enfant ferme la lecture du pipe avant l'exécution */

        last_exit_code = commandfinder(commande); /* Exécution de la commande avec commandfinder*/

        close(pipefds[1]);

        if (dup2(saved_stdin, STDIN_FILENO) == -1 || /* On remet les descripteurs tels qu'ils étaient avant l'appel avec une gestion d'erreur */
            dup2(saved_stdout, STDOUT_FILENO) == -1 || 
            dup2(saved_stderr, STDERR_FILENO) == -1) {
                perror("dup2");
                exit(EXIT_FAILURE);
            }

        exit(last_exit_code);

    } else {

        if (dup2(pipefds[0], STDIN_FILENO) == -1) {
            perror("dup2 stdin");
            exit(EXIT_FAILURE);
        }

        close(pipefds[1]); /* Le processus parent ferme l'écriture du pipe avant l'exécution */

        compt=0;
        
        if (cmds[i]!=NULL) { /* Permet de sauter les '|' qu'on n'utilise pas dans les commandes */
            i++;ibis++; 
        }

        char *copy2 = malloc(strlen(input) + 1); /* Deuxième copie de l'input pour "couper" la commande exécutée dans l'enfant */
        strcpy(copy2, input);
        char *temp = malloc(strlen(commande) + 3); /* Pour commande + "| " + '\0' */
        sprintf(temp, "%s| ", commande);
        char *newinput = remove_substring(temp, copy2);

        last_exit_code = commandExecWithPipes(newinput); /*Appel récursif pour exécuter la "suite" des pipes */

        close(pipefds[0]);

        if (dup2(saved_stdin, STDIN_FILENO) == -1 || /*On remet les descripteurs tels qu'ils étaient avant l'appel avec une gestion d'erreur */
            dup2(saved_stdout, STDOUT_FILENO) == -1 || 
            dup2(saved_stderr, STDERR_FILENO) == -1) {
                perror("dup2");
                exit(EXIT_FAILURE);
            }

        free(copy2);
        free(temp);
        free(newinput);
        free(commande);
    }

    int status;
    while (waitpid(-1, &status, 0) > 0) { /* On attend que tous les processus enfants se terminent */
        if (WIFEXITED(status)) {
            last_exit_code = WEXITSTATUS(status);
            break;
        }
    }

    free(copy);
    free(cmds); /* Deepfree */
    close(saved_stdin);
    close(saved_stdout);
    close(saved_stderr);

    return last_exit_code;
}

/*commandExec input permet de séparer l'entrée input de l'utilisateur par rapport aux ';' présents tout en ignorant les ';' présents entre accolade 
car ils font partie d'une commande qui sera exécutée plus tard avec laquelle la fonction sera rappelée*/
int commandExec (char* input) {
    int saved_stdin = dup(STDIN_FILENO); /*Sauvegarde des descripteurs pour les remettre après redirection*/
    int saved_stdout = dup(STDOUT_FILENO);
    int saved_stderr = dup(STDERR_FILENO);
    char *copy = malloc (sizeof(char)*strlen(input)+1); /*Copie de l'input pour pouvoir s'en servir*/
    strcpy (copy,input);
    char **cmds = stringSeparator(copy," "); /*Sépare les commandes à executer*/
    int i = 0; /*Commande qui sert dans la recherche de la taille de la commande*/
    int compt = 0; /*Sert à voir si les accolades sont ouvertes ou pas pour savoir si on est dans une commande ou pas*/
    int n = 0; /*Taille du malloc*/
    int ibis = 0; /*Deuxième compteur qui sert lors de la réecriture de la commande*/
    while(cmds[i]!=NULL){ /*Execute chaque commande une par une*/
        while(cmds[i] != NULL && ((compt>0) || (strcmp(cmds[i],";"))!=0) ) { /*Tant qu'il y a encore des mots et que le point-virgules fait partie d'une commande*/
            if (strcmp(cmds[i],"{")==0) {compt++;} /*On compte les accolades ouvrantes et fermantes pour savoir si la commande est finie ou pas encore*/
            if (strcmp(cmds[i],"}")==0) {compt--;} /*Trop d'accolades fermantes est une erreur de syntaxe*/
            n = n + strlen(cmds[i]) + 1;
            i++;
        }
        char* commande = malloc (sizeof(char)*(n+1)); /*Permet de vider la chaîne à chaque passage tout en ayant la bonne taille*/
        *commande = '\0';
        n = 0;
        compt = 0;
        while(cmds[ibis] != NULL && ((compt>0) || (strcmp(cmds[ibis],";"))!=0) ) { /*Tant qu'il y a encore des mots ou que le point-virgules fait partie d'une commande*/
            if (strcmp(cmds[ibis],"{")==0) {compt++;}
            if (strcmp(cmds[ibis],"}")==0) {compt--;}
            commande = strcat(commande,cmds[ibis]); /*Ecrit la commande en ajoutant un espace entre chaque mot*/
            commande = strcat(commande," ");
            ibis++;
        }
        last_exit_code = commandExecWithPipes(commande); /*Gestion de l'input*/
        if (dup2(saved_stdin, STDIN_FILENO) == -1 || /*On remet les descripteur tels qu'ils étaient avant l'appel avec une gestion d'erreur*/
        dup2(saved_stdout, STDOUT_FILENO) == -1 || 
        dup2(saved_stderr, STDERR_FILENO) == -1) {
            perror("dup2");
            exit(EXIT_FAILURE);
        }
        free(commande); /*On libère la commande qui vient d'être faite avant de malloc une nouvelle commande*/
        compt=0;
        if (cmds[i]!=NULL) { i++;ibis++; } /*Permet de sauter les ';' qu'on n'utilise pas dans les commandes*/
        if(SIG==SIGINT){
            free(cmds);
            free(copy);
            close(saved_stdin);
            close(saved_stdout);
            close(saved_stderr);
            return last_exit_code;
        }
    }
    free(cmds);
    free(copy);
    close(saved_stdin);
    close(saved_stdout);
    close(saved_stderr);
    return last_exit_code;
}