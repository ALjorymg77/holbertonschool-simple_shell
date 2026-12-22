#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "shell.h"

/**
 * get_path - Find the value of PATH in the environment.
 *
 * Return: The text after "PATH=", or NULL if PATH is not set.
 */
static const char *get_path(void)
{
	size_t index;

	for (index = 0; environ != NULL && environ[index] != NULL; index++)
	{
		if (strncmp(environ[index], "PATH=", 5) == 0)
			return (environ[index] + 5);
	}
	return (NULL);
}

/**
 * join_path - Build "directory/command" in a new buffer.
 * @directory: Start of the directory name (not null-terminated).
 * @length: Length of the directory name; 0 means the current directory.
 * @command: Command name to append.
 *
 * Return: The allocated path, or NULL on allocation failure.
 */
static char *join_path(const char *directory, size_t length,
		       const char *command)
{
	char *full = malloc(length + strlen(command) + 2);

	if (full == NULL)
		return (NULL);
	memcpy(full, directory, length);
	if (length > 0)
		full[length++] = '/';
	strcpy(full + length, command);
	return (full);
}

/**
 * check_file - Check that a path is a regular file we can execute.
 * @path: Path to check.
 *
 * Return: 0 if it can be executed, or -1 with errno set.
 */
static int check_file(const char *path)
{
	struct stat info;

	if (stat(path, &info) == -1)
		return (-1);
	if (!S_ISREG(info.st_mode))
	{
		errno = EACCES;
		return (-1);
	}
	return (access(path, X_OK));
}

/**
 * find_command - Find the file to execute for a command.
 * @command: Command typed by the user.
 *
 * Description: A command containing '/' is used as it is. Any other command
 * is searched for in each PATH directory, from left to right.
 * Return: The allocated path to execute, or NULL with errno set.
 */
char *find_command(const char *command)
{
	const char *path = strchr(command, '/') != NULL ? "" : get_path();
	const char *end;
	char *full;
	int error = ENOENT;

	while (path != NULL)
	{
		end = strchr(path, ':');
		if (end == NULL)
			end = path + strlen(path);
		full = join_path(path, end - path, command);
		if (full == NULL)
			return (NULL);
		if (check_file(full) == 0)
			return (full);
		if (errno != ENOENT && errno != ENOTDIR)
			error = errno;
		free(full);
		path = *end == ':' ? end + 1 : NULL;
	}
	errno = error;
	return (NULL);
}
