/* tokentest.h - ask Discord whether the saved token still works.
 *
 * The Settings page needs one thing the install flow never did: a way to tell
 * "my token is dead" from "the payload is not running". Upstream only finds out
 * by connecting the gateway, which needs the payload, an enabler and a restart.
 * One GET to /users/@me answers the same question while the user is standing
 * there with the setup app open.
 */
#ifndef INSTALLER_TOKENTEST_H
#define INSTALLER_TOKENTEST_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Blocking. `token` is the raw user token; `summary` receives one sentence.
 * Returns 0 when Discord accepted the token, 1 when it did not, -1 when the
 * check could not be made at all (no token, no network).
 *
 * Never sends the token anywhere except discord.com. */
int tokentest_run(const char *token, char *summary, size_t cap);

#ifdef __cplusplus
}
#endif

#endif
