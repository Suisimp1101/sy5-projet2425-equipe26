#ifndef COMMANDS_H
#define COMMANDS_H

int ftype_fsh(char* pathname);
int cd_fsh(char* pathname);
int pwd_fsh();
int exit_fsh(int val);
int for_fsh (char* file, char* rep, char* cmd_line);
int if_fsh (char** commands);

#endif