#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "utilities.h"
#include "commands.h"
#include "signals.h"
#include "inputHandler.h"

/* BOUCLE MAIN */

int main() {
    initSignals();
    rl_outstream = stderr;
    int last_exit_code = 0;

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
        last_exit_code = commandExec(input); /*Gestion de l'input*/
        free(input); /* Libération de la mémoire allouée par readline */
    }

    return last_exit_code;
}