#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "utilities.h"
#include "commands.h"

#define BUFFER_SIZE 4096
#define PROMPT_MAX_LENGTH 30


/* BOUCLE MAIN */

int main() {
    rl_outstream = stderr;
    int last_exit_code = 0;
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