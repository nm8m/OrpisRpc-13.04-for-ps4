#ifndef ORBISRPC_REDACT_H
#define ORBISRPC_REDACT_H

/* redact.h - strip credential-shaped text out of anything that reaches a log.
 *
 * Header-only on purpose: the daemon and the setup app are separate build
 * trees and both write logs, so one static inline implementation serves both
 * without touching either source list.
 *
 * Two shapes are removed:
 *   1. the quoted JSON value of a credential key ("token", "qos_token",
 *      "authorization"), whatever it contains. A malformed token is still a
 *      token, and the shape rule below would let a short or truncated one
 *      through.
 *   2. a Discord user token recognised by shape: exactly two dots, three
 *      base64url runs (20+ characters, then 4+, then 20+), 50 characters or
 *      more in total, with at least one digit and one capital letter. The
 *      middle run is short in real tokens, so it cannot be held to 20.
 *
 * Nothing else changes. URLs, version strings, hostnames and title ids stay
 * readable, because a log that hides everything explains nothing.
 */

#include <stddef.h>
#include <string.h>

#define REDACT_MARK "[redacted]"
#define REDACT_MARK_LEN (sizeof(REDACT_MARK) - 1)

static inline int redact_b64url(unsigned char c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
	       (c >= '0' && c <= '9') || c == '_' || c == '-';
}

/* 1 when s[0..n) has the shape of a Discord user token. */
static inline int redact_token_shape(const char *s, size_t n)
{
	size_t i, dots = 0, seg = 0, first = 0, middle = 0, last = 0;
	int digit = 0, upper = 0;

	if (!s || n < 50) return 0;
	for (i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];
		if (c == '.') {
			dots++;
			if (dots == 1) first = seg;
			else if (dots == 2) middle = seg;
			else return 0;
			seg = 0;
			continue;
		}
		if (!redact_b64url(c)) return 0;
		seg++;
		if (c >= '0' && c <= '9') digit = 1;
		if (c >= 'A' && c <= 'Z') upper = 1;
	}
	last = seg;
	return dots == 2 && first >= 20 && middle >= 4 && last >= 20 &&
	       digit && upper;
}

/* Length of a credential key at s, or 0. Matches the quoted key itself. */
static inline size_t redact_key_len(const char *s, size_t avail)
{
	static const char *const keys[] = {
		"\"token\"", "\"qos_token\"", "\"authorization\""
	};
	size_t k;

	for (k = 0; k < sizeof keys / sizeof keys[0]; k++) {
		size_t kl = strlen(keys[k]);
		if (avail >= kl && memcmp(s, keys[k], kl) == 0) return kl;
	}
	return 0;
}

static inline void redact_put(char *out, size_t cap, size_t *o,
                              const char *s, size_t n)
{
	if (*o >= cap - 1) return;
	if (n > cap - 1 - *o) n = cap - 1 - *o;
	memcpy(out + *o, s, n);
	*o += n;
}

/* Copy in to out with credentials replaced by REDACT_MARK.
 * Returns the number of bytes written, excluding the terminating NUL.
 * Output is always NUL-terminated, and truncation never leaves a partial
 * escape in place. */
static inline size_t redact_secrets(const char *in, char *out, size_t cap)
{
	size_t i = 0, o = 0, len;

	if (!in || !out || cap < 2) return 0;
	len = strlen(in);

	while (i < len) {
		size_t kl = redact_key_len(in + i, len - i);

		if (kl) {
			size_t j;
			redact_put(out, cap, &o, in + i, kl);
			i += kl;
			j = i;
			while (j < len && (in[j] == ' ' || in[j] == '\t')) j++;
			if (j < len && in[j] == ':') {
				j++;
				while (j < len && (in[j] == ' ' || in[j] == '\t')) j++;
				redact_put(out, cap, &o, in + i, j - i);
				i = j;
				if (i < len && in[i] == '"') {
					size_t e = i + 1;
					while (e < len && in[e] != '"') {
						if (in[e] == '\\' && e + 1 < len) e++;
						e++;
					}
					if (e < len) e++; /* closing quote */
					redact_put(out, cap, &o, "\"" REDACT_MARK "\"",
					           1 + REDACT_MARK_LEN + 1);
					i = e;
				}
			}
			continue;
		}

		if (redact_b64url((unsigned char)in[i]) || in[i] == '.') {
			size_t j = i;
			while (j < len &&
			       (redact_b64url((unsigned char)in[j]) || in[j] == '.'))
				j++;
			if (redact_token_shape(in + i, j - i))
				redact_put(out, cap, &o, REDACT_MARK, REDACT_MARK_LEN);
			else
				redact_put(out, cap, &o, in + i, j - i);
			i = j;
			continue;
		}

		redact_put(out, cap, &o, in + i, 1);
		i++;
	}

	out[o] = '\0';
	return o;
}

#endif /* ORBISRPC_REDACT_H */
