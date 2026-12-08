/* discordauth.h - turning a /users/@me answer into one readable line.
 *
 * Pure string handling, no network and no PS4 headers, so the host tests drive
 * it directly. The network half lives in tokentest.cpp.
 */
#ifndef INSTALLER_DISCORDAUTH_H
#define INSTALLER_DISCORDAUTH_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Describe what Discord said about a token.
 *
 * `status` is the HTTP status, or 0 when no response arrived at all.
 * `body` is the response body, or NULL.
 *
 * Writes one sentence into `out`. Never empty: an unreadable answer still says
 * what the status was, because "Discord answered 400" is the fact worth having.
 */
void discordauth_summary(int status, const char *body, char *out, size_t cap);

/* Pull `username` out of a /users/@me body. Returns 1 and fills `out` when
 * found, 0 otherwise. Exposed for the tests. */
int discordauth_username(const char *body, char *out, size_t cap);

#ifdef __cplusplus
}
#endif

#endif
