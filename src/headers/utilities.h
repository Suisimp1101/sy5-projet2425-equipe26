#ifndef UTILITIES_H
#define UTILITIES_H

char* revstr (char* str);
char* concatCommand(char** commands , char* replace , int index, char* rep); /*Déclaration des fonctions*/
char** stringSeparator (char* s,const char* sep);
char* replaceAllOccurrences(const char* str, const char* to_replace, const char* replacement);
char* format_prompt(int last_exit_code);
int commandfinder (char* str);
int is_type(char* filepath, char* type);
int get_ext(char* filepath, char* ext);
int commandExec (char* input);
int commandExecWithPipes(char* input);

#endif
