#ifndef ORBISRPC_LOCALPACK_H
#define ORBISRPC_LOCALPACK_H

#include <stddef.h>

/* localpack.h - a title id -> name/cover table that lives on the console.
 *
 * Why this exists: every name source the daemon had until now needed the
 * network (Sony TMDB on port 80, pkg-zone, retro indexes, the community list),
 * and TMDB is the only one that carries retail ids. A console whose port 80 or
 * DNS path does not work therefore showed the raw title id and no cover for
 * every retail game, which reads as a broken card rather than a failed lookup.
 *
 * The pack is a plain JSON array, the same shape as config/custom.json:
 *
 *   [ {"id":"CUSA00001","name":"Some Game","cover":"https://.../a.png"}, ... ]
 *
 * It is read from LOCALPACK_PATH once per boot, and only when a title needs
 * resolving. A missing or malformed file is not an error: the chain simply
 * moves on to the network sources as before.
 */

#define LOCALPACK_PATH "/data/orbisRPC/titles.json"
#define LOCALPACK_MAX_ENTRIES 512
#define LOCALPACK_ID_MAX 12
#define LOCALPACK_NAME_MAX 128
#define LOCALPACK_URL_MAX 256

/* Parse a pack body into the in-memory table. Returns the number of entries
 * kept, or -1 when the body is not a JSON array. Pure: no file I/O, so the
 * host tests drive it directly. A second call replaces the table. */
int localpack_load_text(const char *json, size_t len);

/* Drop the table. Tests only. */
void localpack_reset(void);

/* Number of entries currently held. */
int localpack_count(void);

/* Look up one title id. Returns 0 on a hit and fills name (and url when the
 * entry carries a cover and url_cap allows it), -1 on a miss or when the pack
 * has not been loaded. Loads the pack from LOCALPACK_PATH on first use. */
int localpack_resolve(const char *title_id, char *name, size_t name_cap,
                      char *url, size_t url_cap);

#endif /* ORBISRPC_LOCALPACK_H */
