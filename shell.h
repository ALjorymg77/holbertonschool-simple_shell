#ifndef SHELL_H
#define SHELL_H

extern char **environ;

char *find_command(const char *command);

#endif /* SHELL_H */
