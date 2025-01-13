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
#include "utilities.h"
#include <signal.h>

extern int last_exit_code; //Permet d'utiliser la variable last_exit_code
extern int SIG; //Permet de savoir si on a terminé la dernière commande avec un signal
int isChild = 0; //0 si on est pas un processus enfant , 1 sinon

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
    if (strcmp(commands[0],"if")!=0 && contains_redirection(commands)) {
        if(handle_redirections(commands)==-1){free(commands); return 1;}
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
                    SIG = WTERMSIG(status); /*Prends le signal qui a terminé le processus*/
                    if(SIG == 2 || SIG == 15){
                        last_exit_code = 255;
                    }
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