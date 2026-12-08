/* cardtext.c - see cardtext.h. */
#include "cardtext.h"

#include <stdio.h>
#include <string.h>

static int is_space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* Remove a trailing suffix, case-insensitively, if present. */
static size_t drop_suffix(const char *s, size_t n, const char *suffix)
{
    size_t sl = strlen(suffix);
    size_t i;

    if (n <= sl) return n;
    for (i = 0; i < sl; i++) {
        unsigned char a = (unsigned char)s[n - sl + i];
        unsigned char b = (unsigned char)suffix[i];
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (unsigned char)(b - 'A' + 'a');
        if (a != b) return n;
    }
    n -= sl;
    while (n && is_space((unsigned char)s[n - 1])) n--;
    return n;
}

void card_clean_name(const char *in, char *out, size_t cap)
{
    size_t n, i, o = 0;
    int last_space = 1;

    if (!out || cap == 0) return;
    out[0] = '\0';
    if (!in) return;

    n = strlen(in);
    /* Platform suffixes, longest first so " - PlayStation 4" wins over " 4". */
    n = drop_suffix(in, n, " - playstation 4");
    n = drop_suffix(in, n, " - playstation4");
    n = drop_suffix(in, n, " (playstation 4)");
    n = drop_suffix(in, n, " - ps4");
    n = drop_suffix(in, n, " (ps4)");
    n = drop_suffix(in, n, " [ps4]");

    for (i = 0; i < n && o + 1 < cap; i++) {
        unsigned char c = (unsigned char)in[i];

        /* Trademark and copyright marks, as UTF-8 sequences. */
        if (c == 0xE2 && i + 2 < n) {
            unsigned char c1 = (unsigned char)in[i + 1];
            unsigned char c2 = (unsigned char)in[i + 2];
            if (c1 == 0x84 && c2 == 0xA2) { i += 2; continue; } /* U+2122 */
            if (c1 == 0x84 && c2 == 0xAE) { i += 2; continue; } /* U+00AE */
            if (c1 == 0x92 && c2 == 0xA2) { i += 2; continue; } /* U+00A9 */
        }
        /* ASCII fallbacks. */
        if (c == '(' || c == '[') {
            if (i + 2 < n && (in[i + 1] == 'T' || in[i + 1] == 't') &&
                (in[i + 2] == 'M' || in[i + 2] == 'm') &&
                i + 3 < n && (in[i + 3] == ')' || in[i + 3] == ']')) {
                i += 3;
                continue;
            }
            if (i + 2 < n && (in[i + 1] == 'R' || in[i + 1] == 'r') &&
                (in[i + 2] == ')' || in[i + 2] == ']')) {
                i += 2;
                continue;
            }
        }

        if (is_space(c)) {
            if (last_space) continue;   /* collapse runs */
            out[o++] = ' ';
            last_space = 1;
            continue;
        }
        out[o++] = (char)c;
        last_space = 0;
    }

    /* Trim a trailing space the collapse may have left behind. */
    while (o && out[o - 1] == ' ') o--;
    out[o] = '\0';
}

static void append(char *out, size_t cap, const char *s)
{
    size_t n = strlen(out);
    if (n + 1 >= cap) return;
    snprintf(out + n, cap - n, "%s", s);
}

void card_game_state(char *out, size_t cap, const char *fw, int show_fw,
                     int64_t started, int64_t now)
{
    char mins[32];

    if (!out || cap == 0) return;
    out[0] = '\0';
    append(out, cap, "PS4");

    if (started > 0 && now > started) {
        int64_t secs = now - started;
        int64_t minutes = secs / 60;

        if (minutes < 1)
            snprintf(mins, sizeof mins, "just started");
        else if (minutes < 60)
            snprintf(mins, sizeof mins, "%ld min", (long)minutes);
        else
            snprintf(mins, sizeof mins, "%ldh %02ldm", (long)(minutes / 60),
                     (long)(minutes % 60));
        append(out, cap, " - ");
        append(out, cap, mins);
    }

    if (show_fw && fw && fw[0]) {
        append(out, cap, " - ");
        append(out, cap, fw);
    }
}

void card_idle_state(char *out, size_t cap, const char *label,
                     const char *fw, int show_fw)
{
    if (!out || cap == 0) return;
    out[0] = '\0';
    append(out, cap, "PS4");
    if (label && label[0]) {
        append(out, cap, " - ");
        append(out, cap, label);
    }
    if (show_fw && fw && fw[0]) {
        append(out, cap, " - ");
        append(out, cap, fw);
    }
}
