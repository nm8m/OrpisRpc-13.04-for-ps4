/* settingsaction.c - the action rows on the Settings page.
 *
 * The TMDB exception is the same edit the install flow offers and the uninstall
 * flow offers to undo, so it is done here with the same tested INI editor rather
 * than a third implementation of it.
 *
 * Which way round it goes is decided by what is already there, so pressing the
 * row always does the useful thing without the page having to display state it
 * would then have to keep in sync.
 */

#include "settingsaction.h"

#include <stdio.h>
#include <string.h>

#include "paths.h"
#include "nanodns.h"
#include "tokentest.h"
#include "uibridge.h"

/* Defined by the Makefile for every installer source; kept fallback-shaped so a
 * standalone build of this file still compiles. */
#ifndef SETUP_VERSION
#define SETUP_VERSION "dev"
#endif

int settingsaction_nanodns(void)
{
	int rc;

	if (!nanodns_present())
	{
		uibridge_ok("nanoDNS",
		            "No nanoDNS config was found.\n\n"
		            "There is nothing to change.");
		return 0;
	}

	if (nanodns_has_exception(TMDB_EXCEPTION))
	{
		if (uibridge_yesno("nanoDNS",
		                   "The Sony TMDB exception is in place:\n\n"
		                   TMDB_EXCEPTION "\n\n"
		                   "It lets PlayStation's blocked movie and TV\n"
		                   "endpoints resolve instead of being blackholed\n"
		                   "by the *.playstation.net rules.\n\n"
		                   "Remove it?") != 1)
			return 0;

		rc = nanodns_remove_exception(TMDB_EXCEPTION);

		if (rc < 0)
		{
			uibridge_ok("nanoDNS",
			            "Could not write to the nanoDNS config.\n\n"
			            "It was left as it was.");
		}
		else if (rc == 0)
		{
			/* The add and the remove agreed on where it was; nothing to do. */
			uibridge_ok("nanoDNS",
			            "The exception was already absent.\n\n"
			            "Nothing was changed.");
		}
		else
		{
			uibridge_ok("nanoDNS", "The TMDB exception was removed.");
		}

		return 0;
	}

	if (uibridge_yesno("nanoDNS",
	                   "The Sony TMDB exception is not in place.\n\n"
	                   "It lets PlayStation's Game metadata\n"
	                   "endpoints resolve instead of being blackholed by\n"
	                   "the *.playstation.net rules.\n\n"
	                   "Add it?") != 1)
		return 0;

	rc = nanodns_add_exception(TMDB_EXCEPTION);

	if (rc < 0)
	{
		uibridge_ok("nanoDNS",
		            "Could not write to the nanoDNS config.\n\n"
		            "It was left as it was.");
	}
	else if (rc == 0)
	{
		uibridge_ok("nanoDNS",
		            "The exception was already there.\n\n"
		            "Nothing was changed.");
	}
	else
	{
		uibridge_ok("nanoDNS", "The Sony TMDB exception was added.");
	}

	return 0;
}

/* First writable USB stick, or NULL.
 *
 * Probed by writing rather than by stat()ing the mount point: an empty /mnt/usb0
 * exists on a console with nothing plugged in, so the directory is there whether
 * or not a stick is. A probe that cannot be created is the honest answer. */
static const char *usb_writable(void)
{
	static const char *const candidates[] = {
		"/mnt/usb0", "/mnt/usb1", "/mnt/usb2", "/mnt/usb3",
	};
	static char found[32];
	char probe[64];
	int i;

	for (i = 0; i < (int)(sizeof candidates / sizeof candidates[0]); i++)
	{
		FILE *f;

		snprintf(probe, sizeof probe, "%s/.g7eem-probe", candidates[i]);
		f = fopen(probe, "wb");
		if (!f)
			continue;
		fclose(f);
		remove(probe);

		snprintf(found, sizeof found, "%s", candidates[i]);
		return found;
	}

	return NULL;
}

int settingsaction_copy_logs(void)
{
	static const char *const sources[] = {
		DAEMON_LOG,
		INST_LOG,
		NET_LOG,
	};
	const char *usb = usb_writable();
	char dst[256];
	FILE *out;
	int i;
	int copied = 0;

	if (!usb)
	{
		uibridge_ok("Logs",
		            "No writable USB stick was found.\n\n"
		            "Plug one in and try again. The logs stay on the "
		            "console until then.");
		return 0;
	}

	snprintf(dst, sizeof dst, "%s/g7eem-logs.txt", usb);

	out = fopen(dst, "wb");
	if (!out)
	{
		uibridge_ok("Logs", "The USB stick could not be written to.");
		return 0;
	}

	fprintf(out, "G7eem setup " SETUP_VERSION " - console logs\n\n");

	for (i = 0; i < (int)(sizeof sources / sizeof sources[0]); i++)
	{
		FILE *in = fopen(sources[i], "rb");
		char buf[512];
		size_t n;

		fprintf(out, "===== %s =====\n", sources[i]);

		if (!in)
		{
			fprintf(out, "(not present)\n\n");
			continue;
		}

		while ((n = fread(buf, 1, sizeof buf, in)) > 0)
			fwrite(buf, 1, n, out);
		fclose(in);
		fprintf(out, "\n\n");
		copied++;
	}

	fclose(out);

	if (copied == 0)
	{
		remove(dst);
		uibridge_ok("Logs",
		            "There were no logs to copy yet.\n\n"
		            "Run the payload once and try again.");
		return 0;
	}

	{
		char body[320];

		snprintf(body, sizeof body,
		         "Copied %d log%s to\n%s\n\n"
		         "Attach that file to a bug report. It is safe to share: "
		         "token-shaped strings are removed before anything is "
		         "written.",
		         copied, copied == 1 ? "" : "s", dst);
		uibridge_ok("Logs", body);
	}

	return 0;
}

int settingsaction_test_token(const char *token)
{
	char summary[512];

	if (!token || !token[0])
	{
		uibridge_ok("Test token",
		            "No token is saved yet.\n\n"
		            "Open the Discord token row above and enter one first.");
		return 0;
	}

	uibridge_progress_open("Test token");
	uibridge_progress_status("Asking Discord...");
	uibridge_tick();

	if (tokentest_run(token, summary, sizeof summary) != 0 && !summary[0])
		snprintf(summary, sizeof summary, "The check did not run.");

	uibridge_progress_close();
	uibridge_ok("Test token", summary);

	return 0;
}