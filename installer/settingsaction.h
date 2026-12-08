/* settingsaction.h - the action rows on the Settings page.
 *
 * Separate from settings.cpp because those are the page's own model, while this
 * is modal work that happens on top of it: the page keeps its state, a dialog
 * opens, and the page is drawn again afterwards. Keeping them apart is what lets
 * settings.cpp stay free of UI calls.
 *
 * C, so main.cpp can call it directly.
 */
#ifndef INSTALLER_SETTINGSACTION_H
#define INSTALLER_SETTINGSACTION_H

#ifdef __cplusplus
extern "C" {
#endif

/* The nano DNS row: adds or removes the Sony TMDB exception, whichever is
 * currently not true. Shows its own dialogs and returns once they are answered.
 *
 * Safe on a console with no nanoDNS -- says so, rather than reporting a failure
 * for something that was never installed.
 *
 * Always returns 0. The caller has nothing to do with the outcome: every path
 * ends on a dialog that has already said what happened. */
int settingsaction_nanodns(void);

/* The "Test Discord token" row: one GET to /users/@me with the saved token, and
 * a dialog saying what Discord answered.
 *
 * This is the answer to "is my token dead, or is the payload not running" -- a
 * question the app could not answer before without a restart and a wait.
 *
 * Always returns 0; the outcome is in the dialog. */
int settingsaction_test_token(const char *token);

/* The "Copy logs to USB" row: writes the daemon log, the install log and the
 * network trace into one file at the root of the first writable USB stick.
 *
 * One file on purpose. A bug report is a person copying a file off a stick, and
 * three files is three chances to send the wrong one.
 *
 * Always returns 0; says so in a dialog when there is no writable stick. */
int settingsaction_copy_logs(void);

#ifdef __cplusplus
}
#endif

#endif