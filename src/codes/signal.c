#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>
#include "commands.h"

extern int last_exit_code; //Permet d'utiliser la variable last_exit_code
extern int SIG; //Permet de savoir si on a terminé la dernière commande avec un signal
pid_t* childlist; //Liste des enfants à finir lors d'un signal sur le parent
int childs; //Nombre d'enfants
extern int isChild; //Booléen vérifiant si ce processus est un enfant
struct sigaction SIGINTorigin;
struct sigaction SIGTERMorigin;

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
        if(childs >0){
            childlist = realloc(childlist, sizeof(pid_t)*(childs)); 
            for(int i=0;i<childs;i++){ /*Rempli la liste*/
                childlist[i] = tmp[i];
            }
        }
        free(tmp);
        free(childlist);
        childlist = NULL;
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