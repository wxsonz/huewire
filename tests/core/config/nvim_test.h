/* tests/core/config/nvim_test.h: nvim_tier1 helpers for core/config's
** tests. core/config/CONTRACT.md */
#ifndef NVIM_TEST_H
# define NVIM_TEST_H

# include "config_test.h"

/* nvim_tier1's byte (0, 1, or junk such as 0xab when nothing set it),
** read without loading a bool that may not be 0 or 1 */
static inline int	cfg_tier1_byte(const t_config *c)
{
	unsigned char	b;

	memcpy(&b, &c->nvim_tier1, 1);
	return (b);
}

#endif
