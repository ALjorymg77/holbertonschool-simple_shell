#include <stdio.h>
#include <string.h>
#include "shell.h"

/**
 * print_env - Print the current environment, one variable per line.
 *
 * Return: 0 on success, or 1 if the output could not be written.
 */
static int print_env(void)
{
	size_t index;

	for (index = 0; environ != NULL && environ[index] != NULL; index++)
		printf("%s\n", environ[index]);
	return (fflush(stdout) == EOF ? 1 : 0);
}

/**
 * run_builtin - Run a command inside the shell if it is a built-in.
 * @args: Null-terminated argument vector with at least one word.
 * @status: Where to store the status of the built-in.
 *
 * Description: env with arguments is left to the external env program.
 * Return: 1 if a built-in was run, or 0 if the command is not a built-in.
 */
int run_builtin(char **args, int *status)
{
	if (strcmp(args[0], "env") != 0 || args[1] != NULL)
		return (0);
	*status = print_env();
	return (1);
}
