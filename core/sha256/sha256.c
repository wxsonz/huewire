/* core/sha256/sha256.c: stub (DESK-10); the worker fills in the bodies.
** core/sha256/CONTRACT.md */
#include "sha256.h"

void	sha256(const void *data, size_t len, uint8_t out[32])
{
	size_t	i;

	(void)data;
	(void)len;
	for (i = 0; i < 32; i++)
		out[i] = 0;
}

void	sha256_hex(const void *data, size_t len, char out[65])
{
	(void)data;
	(void)len;
	out[0] = '\0';
}
