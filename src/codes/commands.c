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

int aux_for(char* rep, char* curr_file, char* cmd_line, char* searchfile, int* opt, char* param_e, char* param_t){
    int cpt = 0;
    if(opt[0] == 0){    /*pas de -A*/
        if(opt[2] == 1){    /*-e*/
            if(opt[3] == 1){    /*-t*/
                if (curr_file[0]!='.' && get_ext(curr_file,param_e) == 0 && is_type(curr_file,param_t) == 0){     /*cas: -e et -t*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if (curr_file[0]!='.' && get_ext(curr_file,param_e) == 0){       /*cas: -e*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }
        }else{      /*pas de -e*/
            if(opt[3] == 1){    /*-t*/
                if (curr_file[0]!='.' && is_type(curr_file,param_t) == 0){   /*cas: -t*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if (curr_file[0]!='.'){     /*cas: pas d'options*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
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
                if((strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))) && get_ext(curr_file,param_e) == 0 && is_type(curr_file,param_t) == 0){     /*cas: -A, -e et -t*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if((strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))) && get_ext(curr_file,param_e) == 0){       /*cas: -A et -e*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }
        }else{      /*pas de -e*/
            if(opt[3] == 1){    /*-t*/
                if((strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))) && is_type(curr_file,param_t) == 0){   /*cas: -A et -t*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2); 
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
                    if (!modified_cmd) {
                        perror("replaceAllOccurrences");
                    }
                    cpt += commandExec(modified_cmd); 
                    free(modified_cmd);
                }
            }else{      /*pas de -t*/
                if(strcmp(curr_file,".") != 0 && (curr_file[0] != '.' || (curr_file[0]=='.' && curr_file[1] != '.'))){/*cas: -A*/
                    char* full_path = malloc(strlen(rep) + strlen(curr_file) + 2);  
                    if (!full_path) {
                        perror("malloc");
                    }
                    sprintf(full_path, "%s/%s", rep, curr_file);
                    char* modified_cmd = replaceAllOccurrences(cmd_line, searchfile, full_path);  
                    free(full_path);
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

    int* opt = malloc(sizeof(int)*4);   /*tableau d'entiers indiquant la présence ou non d'options*/
    for(int i = 0; i < 4; i++){
        opt[i] = 0;
    }
    char* param_e = malloc(sizeof(char*));        /*paramètre EXT de l'option -e*/
    char* param_t = malloc(sizeof(char*));        /*paramètre de l'option -t*/
    int i = 0;
    int len_opt = 0;            /*compteur d'options dans le tableau options*/
    while(options[len_opt] != NULL){
        len_opt++;
    }
    while(i< len_opt){   /*met les valeurs du tableau à 1 selon si l'option correspondant est présent ou non*/
        if(options[i][0] == '-' && options[i][1] == 'A'){       /*i=0 : "-A", i=1 : "-r", i=2 : "-e", i=3 : "-t"*/
            //printf("presence -A\n");
            opt[0] = 1;
            i++;
        }
        else if(options[i][0] == '-' && options[i][1] == 'r'){
            //printf("presence -r\n");
            opt[1] = 1;
            i++;
        }
        else if(options[i][0] == '-' && options[i][1] == 'e'){
            //printf("presence -e\n");
            opt[2] = 1;
            param_e = options[i+1];
            i++;         /* on saute les paramètres des options -e et -t*/
        }
        else if(options[i][0] == '-' && options[i][1] == 't'){
            //printf("presence -t\n");
            opt[3] = 1;
            param_t = options[i+1];
            i++;
        }else{          /*ignore les paramètres de -e et -t*/
            i++;
        }
    }
    DIR *d ;
    char buffer[BUFFER_SIZE];       /*stocke le répertoire actuel pour y revenir à la fin de l'exécution*/
    char *tmp = (char *) malloc(strlen(getcwd(buffer, BUFFER_SIZE)) + 1);
    strcpy(tmp, getcwd(buffer, BUFFER_SIZE));    
    if(opt[1] == 1){            /*cas où il y a le paramètre -r*/
        cd_fsh(rep);
        d = opendir(".");
    }else{      
        d = opendir(rep);       /*cas où il n'y a pas le paramètre -r*/
    }
    if (d == NULL){     /*cas où l'ouverture du dossier n'a pas marché*/
        perror("opendir");
        free(searchfile);
        return 1;
    }
    struct dirent *curr_file;
    int compt = 0;
    while ((curr_file = readdir(d)) != NULL){
        compt = compt + aux_for(rep,curr_file->d_name,cmd_line,searchfile,opt,param_e,param_t);
        if(opt[1] == 1 && is_type(curr_file->d_name,"d") == 0 && curr_file->d_name[0] != '.'){  /*applique for récursivement en présence de -r*/
            cd_fsh(curr_file->d_name);  
            for_fsh(file,".",cmd_line,options);
            cd_fsh("..");
        }
    }
    cd_fsh(tmp);    /*revient dans le répertoire initial*/
    free(tmp);
    free(searchfile);
    closedir(d);
    free(opt);
    return compt;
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

