/* tokentest.cpp - see tokentest.h. */
#include "tokentest.h"

#include <stdio.h>
#include <string.h>

#include <string>

#include "discordauth.h"
#include "netclient.h"

extern "C" int tokentest_run(const char *token, char *summary, size_t cap)
{
	if (!summary || cap == 0)
		return -1;
	summary[0] = '\0';

	if (!token || !token[0])
	{
		snprintf(summary, cap, "No token is saved yet. Enter one first.");
		return -1;
	}

	// Reference counted and kept for the life of the process, so this is safe
	// even when the update check already started it.
	if (!net::Init())
	{
		snprintf(summary, cap,
		         "The network could not start. Restart the app and try again.");
		return -1;
	}

	net::Request request;

	// A user token goes in the Authorization header as-is; there is no scheme
	// in front of it. 8 KB of body is plenty for one user object.
	if (!request.Begin("https://discord.com/api/v9/users/@me", 8 * 1024,
	                   std::string(token)))
	{
		snprintf(summary, cap, "The check could not start. Try again.");
		return -1;
	}

	request.Wait(NULL, NULL);

	const net::Response &response = request.Result();
	const int status = static_cast<int>(response.statusCode);

	discordauth_summary(status, response.body.c_str(), summary, cap);

	return status == 200 ? 0 : 1;
}
