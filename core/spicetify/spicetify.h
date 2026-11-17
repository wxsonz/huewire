/* core/spicetify/spicetify.h: Spotify's colours through Spicetify.
** core/spicetify/CONTRACT.md */
#ifndef SPICETIFY_H
# define SPICETIFY_H

# include "../types.h"

/* the DevTools port Spotify is launched with (gcs PORT; 9222 is the
** browsers' default); sys/apply passes it to sys/devtools */
# define SPICETIFY_DEVTOOLS_PORT 9223

t_err	spicetify_render(const t_target_in *in, t_render *out);
t_err	spicetify_live_js(const t_target_in *in, t_text *out);

#endif
