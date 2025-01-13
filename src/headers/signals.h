#include <sys/types.h>
#ifndef SIGNALS_H
#define SIGNALS_H

void newChild (pid_t pid);
void cleanChilds();
void killChild(pid_t pid);
void convertSIGINT();
void convertSIGTERM();
void handler (int signal);
void initSignals();

#endif