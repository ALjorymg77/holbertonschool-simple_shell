#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

/**
 * report_exec_error - Print a diagnostic for a command that cannot run.
 * @name: Name used to invoke the shell.
 * @command: Command that failed.
 * @number: Input line number.
 * @interactive: Whether input comes from a terminal.
 *
 * Return: 127 if the command was missing, or 126 for other failures.
 */
static int report_exec_error(const char *name, const char *command,
			     unsigned long number, int interactive)
{
	int error = errno;
	int missing = error == ENOENT || error == ENOTDIR;

	if (interactive)
		perror(name);
	else if (missing)
		fprintf(stderr, "%s: %lu: %s: not found\n", name, number,
			command);
	else
	{
		fprintf(stderr, "%s: %lu: ", name, number);
		errno = error;
		perror(command);
	}
	return (missing ? 127 : 126);
}

/**
 * split_line - Build a null-terminated argument vector from an input line.
 * @line: Buffer whose words become the arguments.
 *
 * Return: The allocated argument vector, or NULL on allocation failure.
 */
static char **split_line(char *line)
{
	const char *delimiters = " \t\n";
	char *cursor;
	char *word;
	char **args;
	size_t count = 0;
	size_t index = 0;
	int in_word = 0;

	for (cursor = line; *cursor != '\0'; cursor++)
	{
		if (*cursor == ' ' || *cursor == '\t' || *cursor == '\n')
			in_word = 0;
		else if (!in_word)
		{
			count++;
			in_word = 1;
		}
	}
	if (count >= (size_t)-1 / sizeof(*args))
	{
		errno = ENOMEM;
		return (NULL);
	}
	args = malloc((count + 1) * sizeof(*args));
	if (args == NULL)
		return (NULL);

	word = strtok(line, delimiters);
	while (word != NULL)
	{
		args[index++] = word;
		word = strtok(NULL, delimiters);
	}
	args[index] = NULL;
	return (args);
}

/**
 * run_command - Execute a command in a child process and wait for it.
 * @name: Name used to invoke the shell.
 * @line: Input buffer to release if execve fails in the child.
 * @args: Null-terminated argument vector to pass to execve.
 * @number: Input line number.
 * @interactive: Whether input comes from a terminal.
 *
 * Return: The command's exit status, 127 or 126 if it cannot be run, or 1 if
 * fork or waitpid fails.
 */
static int run_command(const char *name, char *line, char **args,
		       unsigned long number, int interactive)
{
	pid_t child;
	pid_t result;
	int status;
	char *path = find_command(args[0]);

	if (path == NULL)
		return (report_exec_error(name, args[0], number, interactive));
	child = fork();
	if (child == -1)
	{
		perror(name);
		free(path);
		return (1);
	}
	if (child == 0)
	{
		execve(path, args, environ);
		status = report_exec_error(name, args[0], number, interactive);
		free(path);
		free(args);
		free(line);
		_exit(status);
	}
	free(path);
	do {
		result = waitpid(child, &status, 0);
	} while (result == -1 && errno == EINTR);
	if (result == -1)
	{
		perror(name);
		return (1);
	}
	if (WIFEXITED(status))
		return (WEXITSTATUS(status));
	if (WIFSIGNALED(status))
		return (128 + WTERMSIG(status));
	return (1);
}

/**
 * main - Read and run one command per input line.
 * @argc: Number of arguments passed to the shell.
 * @argv: Argument vector used to get the shell's invocation name.
 *
 * Return: Last command status, 0 for empty input, or 1 on input failure.
 */
int main(int argc, char **argv)
{
	char *line = NULL;
	char **args;
	size_t capacity = 0;
	unsigned long number = 0;
	int interactive = isatty(STDIN_FILENO);
	int status = 0;

	(void)argc;
	while (1)
	{
		if (interactive)
			write(STDOUT_FILENO, "#cisfun$ ", 9);
		errno = 0;
		if (getline(&line, &capacity, stdin) == -1)
			break;
		number++;
		args = split_line(line);
		if (args == NULL)
			break;
		if (args[0] != NULL && strcmp(args[0], "exit") == 0)
		{
			free(args);
			free(line);
			return (status);
		}
		if (args[0] != NULL && !run_builtin(args, &status))
			status = run_command(argv[0], line, args, number,
					     interactive);
		free(args);
	}
	if (errno != 0)
	{
		perror(argv[0]);
		status = 1;
	}
	else if (interactive)
		write(STDOUT_FILENO, "\n", 1);
	free(line);
	return (status);
}
