#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "main.h"

/**
 * print_error - prints a file error and exits
 * @code: 98 for read error, 99 for write error
 * @name: name of the file
 */
void print_error(int code, char *name)
{
	if (code == 98)
		dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", name);
	else
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", name);
	exit(code);
}

/**
 * close_fd - closes a file descriptor
 * @fd: file descriptor
 */
void close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * main - copies the content of a file to another file
 * @ac: number of arguments
 * @av: array of arguments
 *
 * Return: Always 0.
 */
int main(int ac, char **av)
{
	int from, to;
	ssize_t r;
	char buf[1024];

	if (ac != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}
	from = open(av[1], O_RDONLY);
	if (from == -1)
		print_error(98, av[1]);
	r = read(from, buf, 1024);
	if (r == -1)
		print_error(98, av[1]);
	to = open(av[2], O_WRONLY | O_CREAT | O_TRUNC, 0664);
	if (to == -1)
		print_error(99, av[2]);
	while (r > 0)
	{
		if (write(to, buf, r) != r)
			print_error(99, av[2]);
		r = read(from, buf, 1024);
		if (r == -1)
			print_error(98, av[1]);
	}
	close_fd(from);
	close_fd(to);
	return (0);
}
