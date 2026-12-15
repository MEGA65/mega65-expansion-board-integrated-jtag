// Host tests for the firmware file rules in src/firmware_files.c.
// Run with tests/firmware/run.sh.
#include <stdio.h>
#include <string.h>

#include "firmware_files.h"

// Storage stubs: a fake card with a few folders.
typedef struct { const char *dir, *name; uint32_t size; bool is_dir; } fake_t;
static const fake_t card[] = {
    { "/", "mega65-pico-jtag-factory.uf2", 1200000, false },
    { "/", "notes.txt", 10, false },
    { "/", "FIRMWARE", 0, true },
    { "/", "core.cor", 5000000, false },
    { "FIRMWARE", "test build (2).uf2", 1300000, false },
    { "FIRMWARE", "old.UF2", 1100000, false },
    { "FIRMWARE", "bad name?.uf2", 1, false },
    { "DOWNLOADS", "mega65-integrated-jtag-firmware.uf2", 1250000, false },
    { "DOWNLOADS", "download-00.dat", 9, false },
};

list_result_t storage_list_dir(const char *path, storage_list_cb_t cb, void *ctx)
{
    storage_timestamp_t ts = { .valid = true, .year = 2026, .month = 12, .day = 4,
                               .hour = 13, .minute = 40 };
    for (size_t i = 0; i < sizeof card / sizeof card[0]; i++) {
        if (strcmp(card[i].dir, path) != 0) continue;
        if (!cb(card[i].name, card[i].size, card[i].is_dir, &ts, ctx)) return lrFull;
    }
    return lrSuccess;
}
// An in-memory UF2 for the build-marker scan, served as FIRMWARE/old.UF2.
static uint8_t uf2[512 * 6];
static size_t uf2_len, uf2_pos;
bool storage_open(storage_file_t *f, const char *path) { (void)f; uf2_pos = 0; return strcmp(path, "FIRMWARE/old.UF2") == 0; }
void storage_close(storage_file_t *f) { (void)f; }
uint32_t storage_size(storage_file_t *f) { (void)f; return (uint32_t)uf2_len; }
bool storage_read(storage_file_t *f, void *buf, size_t len, size_t *got)
{
    (void)f;
    size_t n = uf2_len - uf2_pos < len ? uf2_len - uf2_pos : len;
    memcpy(buf, uf2 + uf2_pos, n);
    uf2_pos += n;
    *got = n;
    return true;
}

static void put32(uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

// Builds a UF2 whose payloads (256 bytes each) carry `text` starting at
// byte offset `at` of the image, so the text can straddle a block boundary.
static void make_uf2(const char *text, size_t at, unsigned blocks)
{
    memset(uf2, 0, sizeof uf2);
    uint8_t image[256 * 6];
    for (size_t i = 0; i < sizeof image; i++) image[i] = (uint8_t)(0x80 + i % 64);
    if (text) memcpy(image + at, text, strlen(text));
    for (unsigned b = 0; b < blocks; b++) {
        uint8_t *blk = uf2 + 512 * b;
        put32(blk, 0x0A324655u);
        put32(blk + 4, 0x9E5D5157u);
        put32(blk + 16, 256);
        memcpy(blk + 32, image + 256 * b, 256);
        put32(blk + 508, 0x0AB16F30u);
    }
    uf2_len = 512u * blocks;
}

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static char listed[16][96];
static unsigned nlisted;
static bool collect(const char *path, uint32_t size, const storage_timestamp_t *m, void *ctx)
{
    (void)size; (void)m; (void)ctx;
    if (nlisted < 16) snprintf(listed[nlisted++], sizeof listed[0], "%s", path);
    return true;
}

int main(void)
{
    // Upload names.
    CHECK(firmware_upload_name_ok("mega65-pico-jtag-factory.uf2"));
    CHECK(firmware_upload_name_ok("test build (2).uf2"));
    CHECK(firmware_upload_name_ok("X.UF2"));
    CHECK(!firmware_upload_name_ok(".uf2"));
    CHECK(!firmware_upload_name_ok("core.cor"));
    CHECK(!firmware_upload_name_ok("a.uf2.txt"));
    CHECK(!firmware_upload_name_ok("../x.uf2"));
    CHECK(!firmware_upload_name_ok("dir/x.uf2"));
    CHECK(!firmware_upload_name_ok(".hidden.uf2"));
    CHECK(!firmware_upload_name_ok("trailing .uf2"));
    CHECK(!firmware_upload_name_ok("a..b.uf2"));
    CHECK(!firmware_upload_name_ok("bad name?.uf2"));
    CHECK(!firmware_upload_name_ok("semi;colon.uf2"));
    char longname[80];
    memset(longname, 'a', 61); strcpy(longname + 61, ".uf2");      // 65 chars
    CHECK(!firmware_upload_name_ok(longname));
    longname[60] = 0; strcat(longname, ".uf2");                   // 64 chars
    CHECK(firmware_upload_name_ok(longname));

    // Install paths.
    CHECK(firmware_install_path_ok("new.uf2"));
    CHECK(firmware_install_path_ok("/new.uf2"));
    CHECK(firmware_install_path_ok("FIRMWARE/new.uf2"));
    CHECK(firmware_install_path_ok("firmware/new.uf2"));
    CHECK(firmware_install_path_ok("DOWNLOADS/mega65-integrated-jtag-firmware.uf2"));
    CHECK(!firmware_install_path_ok("cores/new.uf2"));
    CHECK(!firmware_install_path_ok("FIRMWARE/sub/new.uf2"));
    CHECK(!firmware_install_path_ok("FIRMWARE/../x.uf2"));
    CHECK(!firmware_install_path_ok("FIRMWAREX/new.uf2"));
    CHECK(!firmware_install_path_ok("WWW/app.uf2"));
    CHECK(!firmware_install_path_ok(""));
    CHECK(!firmware_install_path_ok(NULL));

    // Deletes: FIRMWARE/ and DOWNLOADS/, not the top level.
    CHECK(firmware_delete_path_ok("FIRMWARE/new.uf2"));
    CHECK(firmware_delete_path_ok("/FIRMWARE/new.uf2"));
    CHECK(firmware_delete_path_ok("DOWNLOADS/mega65-integrated-jtag-firmware.uf2"));
    CHECK(firmware_delete_path_ok("downloads/old.uf2"));
    CHECK(!firmware_delete_path_ok("new.uf2"));
    CHECK(!firmware_delete_path_ok("FIRMWARE/core.cor"));
    CHECK(!firmware_delete_path_ok("DOWNLOADS/download-00.dat"));
    CHECK(!firmware_delete_path_ok("DOWNLOADS/../x.uf2"));

    char out[64];
    CHECK(firmware_path_normalise("/FIRMWARE/a.uf2", firmware_install_path_ok, out, sizeof out) &&
          strcmp(out, "FIRMWARE/a.uf2") == 0);
    CHECK(!firmware_path_normalise("cores/a.uf2", firmware_install_path_ok, out, sizeof out));
    CHECK(!firmware_path_normalise("FIRMWARE/a-very-long-name.uf2", firmware_install_path_ok, out, 10));

    // Listing: top level, FIRMWARE/, DOWNLOADS/; UF2s only; bad names skipped.
    unsigned n = firmware_files_list(collect, NULL);
    CHECK(n == 4 && nlisted == 4);
    CHECK(nlisted > 3 && strcmp(listed[0], "mega65-pico-jtag-factory.uf2") == 0);
    CHECK(nlisted > 3 && strcmp(listed[1], "FIRMWARE/test build (2).uf2") == 0);
    CHECK(nlisted > 3 && strcmp(listed[2], "FIRMWARE/old.UF2") == 0);
    CHECK(nlisted > 3 && strcmp(listed[3], "DOWNLOADS/mega65-integrated-jtag-firmware.uf2") == 0);
    for (unsigned i = 0; i < nlisted; i++) CHECK(firmware_install_path_ok(listed[i]));

    CHECK(firmware_file_exists("FIRMWARE/old.UF2"));
    CHECK(!firmware_file_exists("FIRMWARE/missing.uf2"));

    // Build markers in buffers.
    {
        char m[32];
        const char *t1 = "xx build 2026-12-04-837-6174d3f1\0yy";
        CHECK(firmware_find_build_marker((const uint8_t *)t1, 36, m, sizeof m) && strcmp(m, "2026-12-04-837-6174d3f1") == 0);
        const char *t2 = "v0.1 2026-12-04-5-abcdef1 ";
        CHECK(firmware_find_build_marker((const uint8_t *)t2, strlen(t2), m, sizeof m) && strcmp(m, "2026-12-04-5-abcdef1") == 0);
        const char *cut = "2026-12-04-837-6174d3f1";      // no byte after it: not certain it ended
        CHECK(!firmware_find_build_marker((const uint8_t *)cut, strlen(cut), m, sizeof m));
        const char *noise = "12026-12-04-837-6174d3f1 2026-12-04 2026-12-04-837-xyz 2026-12-04-12345-abcdef12 ";
        CHECK(!firmware_find_build_marker((const uint8_t *)noise, strlen(noise), m, sizeof m));
        const char *upper = "2026-12-04-837-6174D3F1 ";
        CHECK(!firmware_find_build_marker((const uint8_t *)upper, strlen(upper), m, sizeof m));
    }

    // Build markers in UF2 files, including split across two blocks; results
    // are cached by path and size.
    {
        char m[32];
        make_uf2("2026-12-04-835-6174d3f1", 100, 4);
        CHECK(firmware_uf2_build("FIRMWARE/old.UF2", m, sizeof m) && strcmp(m, "2026-12-04-835-6174d3f1") == 0);
        make_uf2("2026-12-04-837-6174d3f1", 250, 5);            // straddles blocks 0 and 1
        CHECK(firmware_uf2_build("FIRMWARE/old.UF2", m, sizeof m) && strcmp(m, "2026-12-04-837-6174d3f1") == 0);
        make_uf2("2026-12-04-901-aaaaaaaa", 600, 5);            // same size: cached answer
        CHECK(firmware_uf2_build("FIRMWARE/old.UF2", m, sizeof m) && strcmp(m, "2026-12-04-837-6174d3f1") == 0);
        make_uf2(NULL, 0, 3);
        CHECK(!firmware_uf2_build("FIRMWARE/old.UF2", m, sizeof m) && m[0] == 0);
        CHECK(!firmware_uf2_build("FIRMWARE/missing.uf2", m, sizeof m));
    }

    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("firmware_files: all tests passed\n");
    return 0;
}
