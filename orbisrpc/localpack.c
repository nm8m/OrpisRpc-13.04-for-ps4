/* localpack.c - see localpack.h.
 *
 * Fixed-size table, exact-match lookup, parsed once. No allocation per entry
 * and no hashing: a pack of a few hundred titles is searched linearly, which
 * costs microseconds and cannot fragment the payload's heap.
 */
#include "localpack.h"
#include "jsonlite.h"
#include "log.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    char id[LOCALPACK_ID_MAX];
    char name[LOCALPACK_NAME_MAX];
    char cover[LOCALPACK_URL_MAX];
} localpack_entry_t;

static localpack_entry_t s_pack[LOCALPACK_MAX_ENTRIES];
static int s_count;
static int s_loaded;

void localpack_reset(void)
{
    s_count = 0;
    s_loaded = 0;
}

int localpack_count(void)
{
    return s_count;
}

static void copy_field(const jl_val_t *v, char *dst, size_t cap)
{
    if (!v || v->type != JL_STRING || !v->str || !cap) return;
    strncpy(dst, v->str, cap - 1);
    dst[cap - 1] = '\0';
}

int localpack_load_text(const char *json, size_t len)
{
    s_count = 0;
    s_loaded = 1;
    if (!json || !len) return -1;

    jl_val_t *root = jl_parse(json, len);
    if (!root) return -1;
    if (root->type != JL_ARRAY) {
        jl_free(root);
        return -1;
    }

    int kept = 0;
    for (size_t i = 0; i < LOCALPACK_MAX_ENTRIES; i++) {
        const jl_val_t *e = jl_arr_at(root, i);
        if (!e) break;
        if (e->type != JL_OBJECT) continue;

        localpack_entry_t ent;
        memset(&ent, 0, sizeof ent);
        copy_field(jl_obj_get(e, "id"), ent.id, sizeof ent.id);
        copy_field(jl_obj_get(e, "name"), ent.name, sizeof ent.name);
        copy_field(jl_obj_get(e, "cover"), ent.cover, sizeof ent.cover);

        /* An entry without an id or a name is not usable, and a name that is
         * really the id would just re-create the symptom this pack exists to
         * fix. */
        if (!ent.id[0] || !ent.name[0]) continue;
        if (strcmp(ent.id, ent.name) == 0) continue;

        s_pack[kept++] = ent;
    }

    jl_free(root);
    s_count = kept;
    log_msg("localpack: %d titles loaded", s_count);
    return s_count;
}

static int load_from_disk(void)
{
    FILE *f = fopen(LOCALPACK_PATH, "rb");
    if (!f) {
        s_loaded = 1; /* a missing pack is normal, do not retry every poll */
        log_msg("localpack: %s not present", LOCALPACK_PATH);
        return -1;
    }
    /* 512 entries of ~400 bytes of JSON is well under this; the cap is here so
     * a hostile or corrupted file cannot be read into memory whole. */
    static char buf[192 * 1024];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = '\0';
    if (localpack_load_text(buf, n) < 0) {
        log_msg("localpack: %s is not a JSON array; ignored", LOCALPACK_PATH);
        return -1;
    }
    return 0;
}

int localpack_resolve(const char *title_id, char *name, size_t name_cap,
                      char *url, size_t url_cap)
{
    if (name && name_cap) name[0] = '\0';
    if (url && url_cap) url[0] = '\0';
    if (!title_id || !title_id[0] || !name || !name_cap) return -1;

    if (!s_loaded && load_from_disk() < 0) return -1;
    if (!s_count) return -1;

    for (int i = 0; i < s_count; i++) {
        if (strcmp(s_pack[i].id, title_id) != 0) continue;
        strncpy(name, s_pack[i].name, name_cap - 1);
        name[name_cap - 1] = '\0';
        if (url && url_cap && s_pack[i].cover[0]) {
            strncpy(url, s_pack[i].cover, url_cap - 1);
            url[url_cap - 1] = '\0';
        }
        log_msg("localpack: %s -> %s", title_id, name);
        return 0;
    }
    return -1;
}
