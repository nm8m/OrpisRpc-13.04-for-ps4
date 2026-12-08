/* discordauth.c - see discordauth.h. */
#include "discordauth.h"

#include <stdio.h>
#include <string.h>

int discordauth_username(const char *body, char *out, size_t cap)
{
	static const char key[] = "\"username\":\"";
	size_t klen = sizeof key - 1;
	const char *p;
	size_t o = 0;

	if (!out || cap == 0) return 0;
	out[0] = '\0';
	if (!body) return 0;

	p = strstr(body, key);
	if (!p) return 0;
	p += klen;

	while (*p && *p != '"' && o + 1 < cap)
	{
		/* Skip the escape rather than the byte it escapes, so a name with a
		 * quote in it does not end early. The value is shown, not re-parsed. */
		if (*p == '\\' && p[1])
			p++;
		out[o++] = *p++;
	}
	out[o] = '\0';

	return o > 0;
}

void discordauth_summary(int status, const char *body, char *out, size_t cap)
{
	char user[80];

	if (!out || cap == 0) return;
	out[0] = '\0';

	if (status == 0)
	{
		snprintf(out, cap,
		         "No answer from Discord. The console could not reach "
		         "discord.com - check the connection and try again.");
		return;
	}

	if (status == 200)
	{
		if (discordauth_username(body, user, sizeof user))
			snprintf(out, cap, "The token works. Signed in as %s.", user);
		else
			snprintf(out, cap,
			         "The token works. Discord accepted it.");
		return;
	}

	if (status == 401)
	{
		snprintf(out, cap,
		         "Discord rejected this token (401).\n\n"
		         "It has probably been changed since it was saved - changing "
		         "the password or signing out everywhere replaces it. Get a "
		         "fresh one and enter it again.");
		return;
	}

	if (status == 403)
	{
		snprintf(out, cap,
		         "Discord refused the request (403). The account may be "
		         "locked or flagged.");
		return;
	}

	if (status == 429)
	{
		snprintf(out, cap,
		         "Discord is rate limiting this connection (429).\n\n"
		         "Wait a minute and try again.");
		return;
	}

	if (status >= 500)
	{
		snprintf(out, cap,
		         "Discord is having trouble (HTTP %d). The token was not "
		         "judged - try again later.", status);
		return;
	}

	snprintf(out, cap, "Discord answered HTTP %d, which this app did not "
	                   "expect.", status);
}
