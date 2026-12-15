#include "firmware_files.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *const folders[] = { "", M65_FIRMWARE_UPLOAD_DIR, "DOWNLOADS" };

static bool ends_with_uf2(const char *name, size_t len)
{
    if (len < 5) return false;
    const char *ext = name + len - 4;
    return ext[0] == '.' &&
           tolower((unsigned char)ext[1]) == 'u' &&
           tolower((unsigned char)ext[2]) == 'f' &&
           ext[3] == '2';
}

bool firmware_upload_name_ok(const char *name)
{
    if (!name) return false;
    size_t len = strlen(name);
    if (len < 5 || len > M65_FIRMWARE_NAME_MAX) return false;
    if (name[0] == '.' || name[0] == ' ' || name[len - 5] == ' ') return false;
    if (!ends_with_uf2(name, len)) return false;
    for (const char *p = name; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (!isalnum(c) && !strchr("._-+() ", c)) return false;
    }
    if (strstr(name, "..")) return false;
    return true;
}

static bool folder_match(const char *path, const char *folder, const char **name_out)
{
    size_t n = strlen(folder);
    if (n == 0) {
        if (strchr(path, '/')) return false;
        *name_out = path;
        return true;
    }
    for (size_t i = 0; i < n; i++) {
        if (toupper((unsigned char)path[i]) != (unsigned char)folder[i]) return false;
    }
    if (path[n] != '/') return false;
    *name_out = path + n + 1;
    return true;
}

bool firmware_install_path_ok(const char *path)
{
    if (!path) return false;
    if (path[0] == '/') path++;
    for (size_t i = 0; i < sizeof folders / sizeof folders[0]; i++) {
        const char *name;
        if (folder_match(path, folders[i], &name)) return firmware_upload_name_ok(name);
    }
    return false;
}

bool firmware_delete_path_ok(const char *path)
{
    if (!path) return false;
    if (path[0] == '/') path++;
    const char *name;
    return (folder_match(path, M65_FIRMWARE_UPLOAD_DIR, &name) || folder_match(path, "DOWNLOADS", &name)) &&
           firmware_upload_name_ok(name);
}

bool firmware_path_normalise(const char *path, bool (*check)(const char *), char *out, size_t out_len)
{
    if (!path || !check || !check(path)) return false;
    if (path[0] == '/') path++;
    return snprintf(out, out_len, "%s", path) < (int)out_len;
}

bool firmware_file_exists(const char *path)
{
    storage_file_t f;
    if (!path || !storage_open(&f, path)) return false;
    storage_close(&f);
    return true;
}

// --- Build markers ---------------------------------------------------------

static bool is_digit(uint8_t c) { return c >= '0' && c <= '9'; }
static bool is_lower_hex(uint8_t c) { return is_digit(c) || (c >= 'a' && c <= 'f'); }

// Matches YYYY-MM-DD-N-HEX at buf[i], N 1..4 digits, HEX 7..12 lower-case
// hex digits, with a non-hex byte after it. Returns the length or 0.
static size_t marker_at(const uint8_t *buf, size_t len, size_t i)
{
    static const char shape[] = "2###-##-##-";
    size_t p = i;
    for (size_t k = 0; shape[k]; k++, p++) {
        if (p >= len) return 0;
        if (shape[k] == '#') { if (!is_digit(buf[p])) return 0; }
        else if (buf[p] != (uint8_t)shape[k]) return 0;
    }
    size_t digits = 0;
    while (p < len && is_digit(buf[p]) && digits < 5) { p++; digits++; }
    if (digits < 1 || digits > 4 || p >= len || buf[p] != '-') return 0;
    p++;
    size_t hex = 0;
    while (p < len && is_lower_hex(buf[p]) && hex < 13) { p++; hex++; }
    if (hex < 7 || hex > 12 || p >= len) return 0;   // need the ending byte in view
    return p - i;
}

bool firmware_find_build_marker(const uint8_t *buf, size_t len, char *out, size_t out_len)
{
    if (!buf) return false;
    for (size_t i = 0; i + 18 < len; i++) {
        if (buf[i] != '2' || (i > 0 && is_digit(buf[i - 1]))) continue;
        size_t n = marker_at(buf, len, i);
        if (!n) continue;
        if (out && out_len) {
            size_t copy = n < out_len - 1 ? n : out_len - 1;
            memcpy(out, buf + i, copy);
            out[copy] = 0;
        }
        return true;
    }
    return false;
}

#define UF2_MAGIC0 0x0A324655u
#define UF2_MAGIC1 0x9E5D5157u
#define MARKER_CARRY 48u

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

typedef struct {
    char path[96];
    uint32_t size;
    bool found;
    char marker[M65_BUILD_MARKER_MAX];
} marker_cache_t;

static marker_cache_t marker_cache[8];
static unsigned marker_cache_next;

static bool scan_uf2(storage_file_t *f, char *out, size_t out_len)
{
    // Static: the main stack is only 2 KB.
    static uint8_t block[512];
    static uint8_t window[MARKER_CARRY + 476];
    size_t carry = 0;
    size_t got = 0;
    while (storage_read(f, block, sizeof block, &got) && got == sizeof block) {
        if (le32(block) != UF2_MAGIC0 || le32(block + 4) != UF2_MAGIC1) continue;  // e.g. a signature trailer
        uint32_t size = le32(block + 16);
        if (size > 476) continue;
        memcpy(window + carry, block + 32, size);
        size_t len = carry + size;
        if (firmware_find_build_marker(window, len, out, out_len)) return true;
        // Keep the tail, so a marker split across two blocks is still found.
        carry = len < MARKER_CARRY ? len : MARKER_CARRY;
        memmove(window, window + len - carry, carry);
    }
    return false;
}

bool firmware_uf2_build(const char *path, char *out, size_t out_len)
{
    if (!path || !out || !out_len) return false;
    out[0] = 0;
    storage_file_t f;
    if (!storage_open(&f, path)) return false;
    uint32_t size = storage_size(&f);
    for (size_t i = 0; i < sizeof marker_cache / sizeof marker_cache[0]; i++) {
        marker_cache_t *c = &marker_cache[i];
        if (c->path[0] && c->size == size && strcmp(c->path, path) == 0) {
            storage_close(&f);
            snprintf(out, out_len, "%s", c->marker);
            return c->found;
        }
    }
    char marker[M65_BUILD_MARKER_MAX];
    bool found = scan_uf2(&f, marker, sizeof marker);
    storage_close(&f);
    if (!found) marker[0] = 0;
    marker_cache_t *c = &marker_cache[marker_cache_next++ % (sizeof marker_cache / sizeof marker_cache[0])];
    snprintf(c->path, sizeof c->path, "%s", path);
    c->size = size;
    c->found = found;
    snprintf(c->marker, sizeof c->marker, "%s", marker);
    snprintf(out, out_len, "%s", marker);
    return found;
}

typedef struct {
    const char *folder;
    firmware_file_cb_t cb;
    void *ctx;
    unsigned count;
    bool stopped;
} list_state_t;

static bool list_entry(const char *name, uint32_t size, bool is_dir,
                       const storage_timestamp_t *modified, void *ctx)
{
    list_state_t *st = (list_state_t *)ctx;
    if (is_dir || !firmware_upload_name_ok(name)) return true;
    char path[96];
    if (st->folder[0]) snprintf(path, sizeof path, "%s/%s", st->folder, name);
    else snprintf(path, sizeof path, "%s", name);
    st->count++;
    if (!st->cb(path, size, modified, st->ctx)) {
        st->stopped = true;
        return false;
    }
    return true;
}

unsigned firmware_files_list(firmware_file_cb_t cb, void *ctx)
{
    if (!cb) return 0;
    list_state_t st = { .cb = cb, .ctx = ctx };
    for (size_t i = 0; i < sizeof folders / sizeof folders[0] && !st.stopped; i++) {
        st.folder = folders[i];
        // A missing folder is normal (nothing uploaded or fetched yet).
        storage_list_dir(folders[i][0] ? folders[i] : "/", list_entry, &st);
    }
    return st.count;
}
