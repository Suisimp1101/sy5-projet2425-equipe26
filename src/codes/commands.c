#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <dirent.h>
#include "utilities.h"

#define BUFFER_SIZE 4096
#define MAX(X, Y) (((X) > (Y)) ? (X) : (Y))     /*prend le maximum entre X et Y*/

char* prev_dir = NULL;  //variable utilisée pour stocker le chemin du répertoire précédent
extern int last_exit_code; //Permet d'utiliser la variable last_exit_code
extern int SIG; //Permet de savoir si on a terminé la dernière commande avec un signal
pid_t* childlist; //Liste des enfants à finir lors d'un signal sur le parent
int childs; //Nombre d'enfants
extern int isChild; //Booléen vérifiant si ce processus est un enfant
struct sigaction SIGINTorigin;
struct sigaction SIGTERMorigin;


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

/*Fonction aux_for : exécute la ligne de commande présente dans le corps de la boucle for et traite tous les cas d'options*/
int aux_for(char* full_path, char* curr_file, char* cmd_line, char* searchfile, int* opt, char* param_e, char* param_t){        
    int cpt = 0;            /*compteur qui récupère les codes de retour de la ligne de commande*/
    if(opt[0] == 0){    /*pas de -A*/   
        if(opt[2] == 1){    /*-e*/
            if(opt[3] == 1){    /*-t*/
                if (curr_file[0]!='.' && get_ext(full_path,param_e) == 0 && is_type(full_path, param_t) == 0){     /*cas: -e et -t*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);    /*Remplace toutes les occurences de "$file" par le chemin relatif complet*/
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd);   /*applique la nouvelle commande*/
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if (curr_file[0]!='.' && get_ext(full_path,param_e) == 0){       /*cas: -e*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }
        }else{      /*pas de -e*/
            if(opt[3] == 1){    /*-t*/
                if (curr_file[0]!='.' && is_type(full_path, param_t) == 0){   /*cas: -t*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if (curr_file[0]!='.'){     /*cas: pas d'options*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }
        }
    }else{  /*-A*/
        if(opt[2] == 1){    /*-e*/
            if(opt[3] == 1){    /*-t*/
                if((strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))) && get_ext(full_path,param_e) == 0 && is_type(full_path, param_t) == 0){     /*cas: -A, -e et -t*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd);
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if((strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))) && get_ext(full_path,param_e) == 0){       /*cas: -A et -e*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }
        }else{      /*pas de -e*/
            if(opt[3] == 1){    /*-t*/
                if((strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))) && is_type(full_path, param_t) == 0){   /*cas: -A et -t*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if(strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))){/*cas: -A*/
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }
        }
    }
    return cpt;
}

/*for_fsh file rep cmd_line applique cmd_line à tout le répertoire rep selon son tableau d'options et son indicateur file puis renvoie 0 en cas de réussite ou son nombre d'échecs*/
int for_fsh (char* file, char* rep, char* cmd_line, char** options){
    if (!file || !rep || !cmd_line) return 1;

    char* searchfile = malloc(strlen(file) + 2);
    if (!searchfile) {
        perror("malloc");
        return 1;
    }
    sprintf(searchfile, "$%s", file);
    int* opt = malloc(sizeof(int)*5);   /*tableau d'entiers indiquant la présence ou non d'options*/
    for(int i = 0; i < 5; i++){
        opt[i] = 0;
    }
    char* param_e = "";        /*paramètre EXT de l'option -e*/
    char* param_t = "";        /*paramètre de l'option -t*/
    char* param_p = "";        /*paramètre MAX de m'option -p*/
    int i = 0;
    int len_opt = 0;            /*compteur d'options dans le tableau options*/
    while(options[len_opt] != NULL){
        len_opt++;
    }
    while(i< len_opt){   /*met les valeurs du tableau à 1 selon si l'option correspondant est présent ou non*/
        if(options[i][0] == '-' && options[i][1] == 'A'){       /*i=0 : "-A", i=1 : "-r", i=2 : "-e", i=3 : "-t" et i=4 : "-p"*/
            opt[0] = 1;
            i++;
        }
        else if(options[i][0] == '-' && options[i][1] == 'r'){
            opt[1] = 1;
            i++;
        }
        else if(options[i][0] == '-' && options[i][1] == 'e'){
            opt[2] = 1;
            param_e = options[i+1];
            i++;         /* on saute les paramètres des options -e, -t et -p*/
        }
        else if(options[i][0] == '-' && options[i][1] == 't'){
            opt[3] = 1;
            param_t = options[i+1];
            i++;
        }
        else if(options[i][0] == '-' && options[i][1] == 'p'){
            opt[4] = 1;
            param_p = options[i+1];
            i++;
        }else{          
            i++;
        }
    }
    DIR *d ;
    d = opendir(rep);
    if (d == NULL){     /*cas où l'ouverture du dossier n'a pas marché*/
        perror("opendir");
        free(searchfile);
        return 1;
    }
    struct dirent *curr_file;
    int compt = 0;      /*compteur de code de retour*/
    if(opt[4] == 1 || (opt[4] == 1 && atoi(param_p) > 0)){     /*cas où il y a l'option -p*/
        int p[2];
        pipe(p); 
        char* buffer[BUFFER_SIZE];
        int processing = 0;  /*compte le nombre de processus en cours d'exécution*/
        while ((curr_file = readdir(d)) != NULL){
            char* full_path = malloc(strlen(rep) + strlen(curr_file->d_name) + 2);  /* rep / + d_name + \0 */
            if (!full_path) {
                perror("malloc");
            }
            sprintf(full_path, "%s/%s", rep, curr_file->d_name);
            int pid = fork();
            switch(pid){
                case -1 : 
                    perror("fork");
                    return 1;
                    break;

                case 0 : 
                    processing++;
                    if(processing >= atoi(param_p)){
                        read(p[0], buffer, 1);
                        
                    }
                    int run_aux = aux_for(full_path, curr_file->d_name, cmd_line, searchfile, opt, param_e, param_t);   /*récupère le code de retour de la fonction aux_for*/
                    compt = MAX(compt, run_aux);    /*prend le maximum entre le nombre d'erreurs actuelles et celles de la fonction aux_for*/
                    if(opt[1] == 1 && is_type(full_path, "d") == 0 && curr_file->d_name[0] != '.'){  /*applique for récursivement en présence de -r*/
                        int run_for = for_fsh(file, full_path, cmd_line, options);
                        compt = MAX(compt, run_for);
                    }
                    write(p[1], buffer, 1);
                    processing--;
                    exit(0);
                    break;

                default : 
                    while(wait(NULL)>0){}
                    break;
                    
            }
            free(full_path);
        }
    }else{
        while ((curr_file = readdir(d)) != NULL){
            char* full_path = malloc(strlen(rep) + strlen(curr_file->d_name) + 2);  /* rep / + d_name + \0 */
            if (!full_path) {
                perror("malloc");
            }
            sprintf(full_path, "%s/%s", rep, curr_file->d_name);
            int run_aux = aux_for(full_path, curr_file->d_name, cmd_line, searchfile, opt, param_e, param_t);   /*récupère le code de retour de la fonction aux_for*/
            if(SIG==SIGINT){ //Ajouter les free
                return 255;
            }
            compt = MAX(compt, run_aux);    /*prend le maximum entre le nombre d'erreurs actuelles et celles de la fonction aux_for*/
            if(opt[1] == 1 && is_type(full_path, "d") == 0 && curr_file->d_name[0] != '.'){  /*applique for récursivement en présence de -r*/
                int run_for = for_fsh(file, full_path, cmd_line, options);
                compt = MAX(compt, run_for);
            }
            free(full_path);
        }
    }
    closedir(d);
    free(searchfile);
    free(opt);
    return compt;       /*renvoie le code de retour*/
}

/*if_fsh commands permet d'interpréter la commande séparée mot par mot commands et d'agir en conséquence du résultat d'un test*/
int if_fsh (char** commands) {
    char* ifBrace = malloc (sizeof(char)); /*Initialise une variable qui ne sera peut-être pas initialisée après*/
    *ifBrace = '\0';
    int i = 0;
    int containselse = 0; /*Booléen qui permet de savoir si un else est présent*/
    while(commands[i+1]!=NULL){i++;} /*Permet de parcourir la commande depuis la fin*/
    if (strcmp(commands[i],"}")!=0){ /*Vérifie si la syntaxe finie bien par '}*/
        write(STDOUT_FILENO, "Commande introuvable\n", 21);
        free(ifBrace);
        return 1;
    }
    int j = i-1;
    int compt = 1;
    int n = 0;
    while( j!=0 && ((compt!=1) || (strcmp(commands[j],"{"))!=0) ) { /*Lit à partir de la fin pour trouver la taille de la commande entre accolades*/
        if (strcmp(commands[j],"}")==0) {compt++;} /*On compte les accolades ouvrantes et fermantes pour savoir si la commande est finie ou pas encore*/
        if (strcmp(commands[j],"{")==0) {compt--;} /*Trop d'accolades fermantes est une erreur de syntaxe*/
        n = n + strlen(commands[j]) + 1;
        j--;
    }
    if (j==0){ /*Si la boucle finit par le if alors l'accolade n'est pas fermée*/
        write(STDOUT_FILENO, "Commande introuvable\n", 21);
        free(ifBrace);
        return 1;
    }
    char* lastBrace = malloc (sizeof(char)*(n+1));
    *lastBrace = '\0';
    compt = 1;
    int jbis = i-1;
    while( jbis!=0 && ((compt!=1) || (strcmp(commands[jbis],"{"))!=0) ) { /*Rempli le mot lastBrace avec le contenu de la dernière accolade*/
        if (strcmp(commands[jbis],"}")==0) {compt++;}
        if (strcmp(commands[jbis],"{")==0) {compt--;}
        lastBrace = strcat(lastBrace,revstr(commands[jbis])); /*Ecrit à l'envers la commande en ajoutant un espace entre chaque mot*/
        lastBrace = strcat(lastBrace," ");
        jbis--;
    }
    revstr(lastBrace); /*Remet à l'endroit la commande*/
    if (strcmp(commands[j-1],"else")==0){ /*Si il y a un else*/
        containselse = 1;
        jbis = jbis-2; /*On passe directement à l'accolade avant le else*/
        j = j-2;
        if(strcmp(commands[j],"}")!=0){ /*Vérifie la syntaxe*/
            write(STDOUT_FILENO, "Commande introuvable\n", 21);
            free(lastBrace);
            free(ifBrace);
            return 1;
        }
        compt = 1;
        n = 0;
        jbis--; /*On passe au contenu de l'accolade*/
        j--;
        while( j!=0 && ((compt!=1) || (strcmp(commands[j],"{"))!=0) ) {
            if (strcmp(commands[j],"}")==0) {compt++;} /*On compte les accolades ouvrantes et fermantes pour savoir si la commande est finie ou pas encore*/
            if (strcmp(commands[j],"{")==0) {compt--;} /*Trop d'accolades fermantes est une erreur de syntaxe*/
            n = n + strlen(commands[j]) + 1;
            j--;
        }
        if (j==0){
            write(STDOUT_FILENO, "Commande introuvable\n", 21);
            free(lastBrace);
            free(ifBrace);
            return 1;
        }
        ifBrace = malloc (sizeof(char)*(n+1));
        *ifBrace = '\0';
        compt = 1;
        while( jbis!=0 && ((compt!=1) || (strcmp(commands[jbis],"{"))!=0) ) {
            if (strcmp(commands[jbis],"}")==0) {compt++;}
            if (strcmp(commands[jbis],"{")==0) {compt--;}
            ifBrace = strcat(ifBrace,revstr(commands[jbis])); /*Ecrit la commande en ajoutant un espace entre chaque mot*/
            ifBrace = strcat(ifBrace," ");
            jbis--;
        }
        revstr(ifBrace);
    }
    compt = 1;
    n = 0;
    j--;
    while( j!=0 ) {
        n = n + strlen(commands[j]) + 1;
        j--;
    }
    char* test = malloc (sizeof(char)*(n+1));
    *test = '\0';
    compt = 1;
    jbis--;
    while( jbis!=0 ) { /*Vérifie le contenu du test*/
        test = strcat(test,revstr(commands[jbis])); /*Ecrit la commande en ajoutant un espace entre chaque mot*/
        test = strcat(test," ");
        jbis--;
    }
    revstr(test);
    int res = 0; /*Résultat à renvoyer*/
    if (containselse){ /*Si il y a un else*/
        if(commandExec(test)==0){ /*On vérifie le test*/
            res = commandExec(ifBrace); /*Prend la boucle du milieu*/
            free(test); /*Libère la mémoire allouée*/
            free(lastBrace);
            free(ifBrace);
            return res;
        } else {
            res = commandExec(lastBrace); /*Prend la dernière boucle (celle du else)*/
            free(test); /*Libère la mémoire allouée*/
            free(lastBrace);
            free(ifBrace);
            return res;
        }
    } else {
        if(commandExec(test)==0){
            res = commandExec(lastBrace); /*Il n'y a pas de else alors la dernière boucle est celle du if*/
            free(test); /*Libère la mémoire allouée*/
            free(lastBrace);
            free(ifBrace);
            return res;
        } else {
            free(test); /*Libère la mémoire allouée*/
            free(lastBrace);
            free(ifBrace);
            return res; /*Renvoie 0*/
        }
    }
}

/*SIGNAUX*/

/*newChild pid ajoute un enfant dans la liste des enfants et augmente le nombre d'enfants de un*/
void newChild (pid_t pid){
    childlist = realloc(childlist, sizeof(pid_t)*(childs+1)); 
    childlist[childs] = pid;
    childs++;;
}

/*cleanChilds remet à 0 le nombre d'enfants et la liste des enfants*/
void cleanChilds(){
    childs = 0;
    free(childlist);
    childlist = NULL; /*Sera realloc plus tard*/
}

/*killChild pid permet d'enlever l'enfant de pid "pid" du tableau d'enfants à tuer "childlist"*/
void killChild(pid_t pid){
    if(childs>0){ /*Un signal tue tout les enfants alors il est possible d'essayer d'enlever un enfant déjà mort*/
        pid_t* tmp = malloc(sizeof(pid_t)*(childs-1));
        int compt = 0;
        for(int i=0;i<childs;i++){ /*Remplie tmp avec tout les pids sauf celui à enlever*/
            if(childlist[i]!=pid){
                tmp[compt] = childlist[i];
                compt++;
            }
        }
        childs--;
        childlist = realloc(childlist, sizeof(pid_t)*(childs)); 
        for(int i=0;i<childs;i++){ /*Rempli la liste*/
            childlist[i] = tmp[i];
        }
        free(tmp);
    }
}

/*convertSIGINT_pere permet de gérer le cas d'un signal SIGINT chez le pere*/
void convertSIGINT_pere() {
    last_exit_code = 255;
    SIG = SIGINT;
    for (int i=0 ; i<childs; i++){ /*Tue tout les enfants*/
        kill(childlist[i],SIGINT);
    }
    cleanChilds();
}

/*convertSIGINT_fils permet de gérer le cas d'un signal SIGINT chez le fils*/
void convertSIGINT_fils() {
    sigaction(SIGINT,&SIGINTorigin,NULL); /*On rénitialise le signal SIGINT avant de tuer ce fils*/
    raise(SIGINT);
}

/*convertSIGTERM_fils permet de gérer le cas d'un signal SIGTERM chez le fils*/
void convertSIGTERM_fils() {
    sigaction(SIGTERM,&SIGTERMorigin,NULL); /*On rénitialise le signal SIGTERM avant de tuer ce fils*/
    raise(SIGTERM);  
}

/*handlerSignals signal est le handler de signal*/
void handlerSignals (int signal){
    if (signal == SIGINT){ 
        if(isChild==0){ /*On a un comportement différent selon si on est dans le père ou dans un fils*/
            convertSIGINT_pere();
        } else {
            convertSIGINT_fils();
        }
    } else if (signal == SIGTERM) {
        if(isChild==1){ /*Seul le fils peut rentrer ici , vérification au cas où*/
            convertSIGTERM_fils();
        }
    }
}

/*initSignals initie le gestionnaire de signaux*/
void initSignals() {
    struct sigaction act;
    memset(&act,0,sizeof(struct sigaction));
    act.sa_handler = handlerSignals;

    if(isChild==0){ /*Crée des copies des signaux originaux pour les utiliser chez les fils*/
        memset(&SIGTERMorigin,0,sizeof(struct sigaction));
        sigaction(SIGTERM,NULL,&SIGINTorigin);
        memset(&SIGINTorigin,0,sizeof(struct sigaction));
        sigaction(SIGINT, NULL, &SIGTERMorigin);
    }

    if(sigaction(SIGINT, &act, NULL)== -1){
        exit_fsh(1);
    }

    if(isChild){ /*Comportement différent pour le fils et le père pour le signal SIGTERM*/
        if(sigaction(SIGTERM, &act, NULL)== -1){
            exit_fsh(1);
        }
    } else { /*On l'ignore chez le père*/
        act.sa_handler = SIG_IGN;
        if(sigaction(SIGTERM, &act, NULL)== -1){
            exit_fsh(1);
        }
    }
}