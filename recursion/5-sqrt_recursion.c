#include "main.h"

/**
 * sqrt_helper - looks for the natural square root of n, starting from i
 * @n: number
 * @i: current guess
 *
 * Return: square root of n, or -1 if n has none
 */
int sqrt_helper(int n, int i)
{
	if (n / i < i)
		return (-1);
	if (n / i == i && n % i == 0)
		return (i);
	return (sqrt_helper(n, i + 1));
}

/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: number
 *
 * Return: square root of n, or -1 if n has no natural square root
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);
	if (n == 0)
		return (0);
	return (sqrt_helper(n, 1));
}
