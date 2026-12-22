#ifndef SHELL_H
#define SHELL_H

extern char **environ;

char *find_command(const char *command);
int run_builtin(char **args, int *status);

#endif /* SHELL_H */
