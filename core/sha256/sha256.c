/* core/sha256/sha256.c: SHA-256 (FIPS 180-4), written from the standard.
** core/sha256/CONTRACT.md */
#include "sha256.h"

/* FIPS 180-4 4.2.2: the round constants */
static const uint32_t	K_ROUND[64] = {
	0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
	0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
	0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
	0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
	0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
	0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
	0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
	0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
	0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
	0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
	0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
	0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
	0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

/* FIPS 180-4 5.3.3: the initial hash value */
static const uint32_t	H_INIT[8] = {
	0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
	0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
};

static const char	HEX_DIGITS[] = "0123456789abcdef";

/* rotate x right by n bits, where 0 < n < 32 */
static uint32_t	rotr(uint32_t x, uint32_t n)
{
	return ((x >> n) | (x << (32 - n)));
}

/* the big-endian 32-bit word that starts at p */
static uint32_t	load_be32(const uint8_t *p)
{
	return (((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
		| ((uint32_t)p[2] << 8) | (uint32_t)p[3]);
}

/* write v at p as four big-endian bytes */
static void	store_be32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24);
	p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);
	p[3] = (uint8_t)v;
}

/* write v at p as eight big-endian bytes */
static void	store_be64(uint8_t *p, uint64_t v)
{
	store_be32(p, (uint32_t)(v >> 32));
	store_be32(p + 4, (uint32_t)v);
}

static uint32_t	ch(uint32_t x, uint32_t y, uint32_t z)
{
	return ((x & y) ^ (~x & z));
}

static uint32_t	maj(uint32_t x, uint32_t y, uint32_t z)
{
	return ((x & y) ^ (x & z) ^ (y & z));
}

static uint32_t	big_sigma0(uint32_t x)
{
	return (rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22));
}

static uint32_t	big_sigma1(uint32_t x)
{
	return (rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25));
}

static uint32_t	small_sigma0(uint32_t x)
{
	return (rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3));
}

static uint32_t	small_sigma1(uint32_t x)
{
	return (rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10));
}

/* FIPS 180-4 6.2.2: fold one 64-byte block into the hash state */
static void	compress(uint32_t state[8], const uint8_t *block)
{
	uint32_t	w[64];
	uint32_t	t;
	uint32_t	a;
	uint32_t	b;
	uint32_t	c;
	uint32_t	d;
	uint32_t	e;
	uint32_t	f;
	uint32_t	g;
	uint32_t	h;

	/* 1. the message schedule: 16 words from the block, then 48 more */
	for (t = 0; t < 16; t++)
		w[t] = load_be32(block + 4 * t);
	for (t = 16; t < 64; t++)
		w[t] = small_sigma1(w[t - 2]) + w[t - 7]
			+ small_sigma0(w[t - 15]) + w[t - 16];
	/* 2. the working variables start from the state */
	a = state[0];
	b = state[1];
	c = state[2];
	d = state[3];
	e = state[4];
	f = state[5];
	g = state[6];
	h = state[7];
	/* 3. the 64 rounds */
	for (t = 0; t < 64; t++)
	{
		uint32_t	t1;
		uint32_t	t2;

		t1 = h + big_sigma1(e) + ch(e, f, g) + K_ROUND[t] + w[t];
		t2 = big_sigma0(a) + maj(a, b, c);
		h = g;
		g = f;
		f = e;
		e = d + t1;
		d = c;
		c = b;
		b = a;
		a = t1 + t2;
	}
	/* 4. add the rounds' result to the state */
	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
	state[4] += e;
	state[5] += f;
	state[6] += g;
	state[7] += h;
}

void	sha256(const void *data, size_t len, uint8_t out[32])
{
	uint32_t		state[8];
	const uint8_t	*bytes;
	uint8_t			tail[128];
	size_t			blocks;
	size_t			tail_blocks;
	size_t			i;

	bytes = data;
	/* 1. start from the initial hash value */
	for (i = 0; i < 8; i++)
		state[i] = H_INIT[i];
	/* 2. fold in every whole 64-byte block of the message */
	blocks = len / 64;
	for (i = 0; i < blocks; i++)
		compress(state, bytes + 64 * i);
	/* 3. the last partial block: its bytes, a 1 bit, zeros, then the
	** message length in bits. One padded block if the length fits in
	** the 8 bytes left after the 1 bit, otherwise two. */
	size_t			rest;

	rest = len % 64;
	tail_blocks = 1;
	if (rest >= 56)
		tail_blocks = 2;
	for (i = 0; i < 128; i++)
		tail[i] = 0;
	for (i = 0; i < rest; i++)
		tail[i] = bytes[64 * blocks + i];
	tail[rest] = 0x80;
	store_be64(tail + 64 * tail_blocks - 8, (uint64_t)len * 8);
	/* 4. fold in the padded tail */
	for (i = 0; i < tail_blocks; i++)
		compress(state, tail + 64 * i);
	/* 5. the digest is the state, big-endian */
	for (i = 0; i < 8; i++)
		store_be32(out + 4 * i, state[i]);
}

void	sha256_hex(const void *data, size_t len, char out[65])
{
	uint8_t	digest[32];

	/* 1. the raw digest */
	sha256(data, len, digest);
	/* 2. each byte as two lower-case hex digits, high nibble first */
	size_t	i;

	for (i = 0; i < 32; i++)
	{
		out[2 * i] = HEX_DIGITS[digest[i] >> 4];
		out[2 * i + 1] = HEX_DIGITS[digest[i] & 15];
	}
	/* 3. the NUL that ends the 64 digits */
	out[64] = '\0';
}
