#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

/**
 * report_exec_error - Print a diagnostic for a failed execve call.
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
		fprintf(stderr, "%s: %lu: %s: %s\n", name, number, command,
			strerror(error));
	return (missing ? 127 : 126);
}

/**
 * run_command - Execute a command in a child process and wait for it.
 * @name: Name used to invoke the shell.
 * @line: Input buffer to release if execve fails in the child.
 * @command: Single command word inside the input buffer.
 * @number: Input line number.
 * @interactive: Whether input comes from a terminal.
 *
 * Return: The command's exit status, or 1 if fork or waitpid fails.
 */
static int run_command(const char *name, char *line, char *command,
		       unsigned long number, int interactive)
{
	char *args[2];
	pid_t child;
	pid_t result;
	int status;

	child = fork();
	if (child == -1)
	{
		perror(name);
		return (1);
	}
	if (child == 0)
	{
		args[0] = command;
		args[1] = NULL;
		execve(command, args, environ);
		status = report_exec_error(name, command, number, interactive);
		free(line);
		_exit(status);
	}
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
 * Return: Last command status, 0 for empty input, or 1 on read failure.
 */
int main(int argc, char **argv)
{
	char *line = NULL;
	char *command;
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
		command = strtok(line, " \t\n");
		if (command != NULL)
			status = run_command(argv[0], line, command, number,
					     interactive);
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
