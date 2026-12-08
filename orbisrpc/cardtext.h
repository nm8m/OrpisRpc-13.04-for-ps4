#ifndef ORBISRPC_CARDTEXT_H
#define ORBISRPC_CARDTEXT_H

#include <stddef.h>
#include <stdint.h>

/* cardtext.h - the two strings that make the Discord card readable.
 *
 * Discord's activity has three text slots: the title (the application name),
 * a second line (`details`) and a third line (`state`). The daemon used to put
 * "Playing on PlayStation 4" on the second line and the firmware version on the
 * third, which reads as three lines saying the same nothing. These helpers
 * build the two lines the card actually wants:
 *
 *   details : the game's own name, cleaned
 *   state   : "PS4 - 45 min", with the firmware appended only if enabled
 *
 * Pure functions, no I/O, so the host tests drive them directly.
 */

#define CARD_NAME_MAX 100
#define CARD_STATE_MAX 64

/* Copy a display name into out, cleaned for the card:
 *   - trademark marks (tm, (r), (c)) removed
 *   - a trailing platform suffix removed (" - PlayStation 4", " (PS4)")
 *   - runs of whitespace collapsed, ends trimmed
 *   - truncated to CARD_NAME_MAX-1 bytes on a character boundary
 * An empty or all-junk input leaves out empty, which tells the caller to keep
 * the name it already had. */
void card_clean_name(const char *in, char *out, size_t cap);

/* Build the third line for a game.
 * started and now are unix seconds; when started is 0 no playtime is shown.
 * show_fw appends the firmware version, fw may be NULL or "".
 * Examples: "PS4 - 45 min", "PS4 - 45 min - 13.04", "PS4", "PS4 - 13.04". */
void card_game_state(char *out, size_t cap, const char *fw, int show_fw,
                     int64_t started, int64_t now);

/* Build the third line for home / settings / browser, which have no timer:
 * "PS4 - idle", "PS4 - 13.04", "PS4 - idle - 13.04". */
void card_idle_state(char *out, size_t cap, const char *label,
                     const char *fw, int show_fw);

#endif /* ORBISRPC_CARDTEXT_H */
