#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "utilities.h"
#include "commands.h"

/* BOUCLE MAIN */

int main() {
    rl_outstream = stderr;
    int last_exit_code = 0;

    int saved_stdin = dup(STDIN_FILENO);
    int saved_stdout = dup(STDOUT_FILENO);
    int saved_stderr = dup(STDERR_FILENO);

    while (1) {
        char *formatted_prompt = format_prompt(last_exit_code); /*Modification du prompt pour être bien affiché*/
        if(formatted_prompt == NULL){
            fprintf(stderr, "Erreur allocation");
            exit(EXIT_FAILURE);
        }
        char *input = readline(formatted_prompt); /*Demande d'input et affichage du prompt*/
        free(formatted_prompt);
        add_history(input); /*Ajout de l'input dans l'historique pour pouvoir utiliser les flèches*/
        if(input == NULL){exit_fsh(last_exit_code);} /*Vérification du CTRL+D*/
        char **cmds = stringSeparator(input,";"); /*Sépare les commandes à executer*/
        int i = 0;
        while(cmds[i]!=NULL){ /*Execute chaque commande une par une*/
            last_exit_code = commandfinder(cmds[i]); /*Gestion de l'input*/
            if (dup2(saved_stdin, STDIN_FILENO) == -1 || 
            dup2(saved_stdout, STDOUT_FILENO) == -1 || 
            dup2(saved_stderr, STDERR_FILENO) == -1) {
                perror("dup2");
                exit(EXIT_FAILURE);
            }
            i++;
        }
        free(input); /* Libération de la mémoire allouée par readline */
    }
    
    close(saved_stdin);
    close(saved_stdout);
    close(saved_stderr);

    return last_exit_code;
}
