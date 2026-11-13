/* core/sha256/sha256.h: SHA-256 (FIPS 180-4).
** core/sha256/CONTRACT.md */
#ifndef SHA256_H
# define SHA256_H

# include "../types.h"

void	sha256(const void *data, size_t len, uint8_t out[32]);
void	sha256_hex(const void *data, size_t len, char out[65]);

#endif
