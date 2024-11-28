#ifndef UTILITIES_H
#define UTILITIES_H

char* concatCommand(char** commands , char* replace , int index, char* rep); /*Déclaration des fonctions*/
char** stringSeparator (char* s,const char* sep);
void format_prompt(char *formatted_prompt);
int commandfinder (char* str);

#endif