#pragma once

// Firmware files the user can install from the SD card (web Settings ->
// FIRMWARE, AT+FWLIST, AT+FWUPDATE=path).
//
// UF2 files are looked for in the card's top level, FIRMWARE/ (where web
// uploads go) and DOWNLOADS/ (where the mirror fetch puts firmware). Files
// in FIRMWARE/ and DOWNLOADS/ can be deleted from the web page; the top
// level is left to the user.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "storage.h"

#define M65_FIRMWARE_UPLOAD_DIR "FIRMWARE"
#define M65_FIRMWARE_NAME_MAX   64u

// A bare file name for an upload: 1..64 characters, ends in .uf2, no
// folders, and only characters that are safe on FAT and in a URL.
bool firmware_upload_name_ok(const char *name);

// A path that may be installed: NAME.uf2, FIRMWARE/NAME.uf2 or
// DOWNLOADS/NAME.uf2, with NAME as for firmware_upload_name_ok. A leading
// '/' is allowed and ignored.
bool firmware_install_path_ok(const char *path);

// As firmware_install_path_ok, but only in FIRMWARE/ or DOWNLOADS/.
bool firmware_delete_path_ok(const char *path);

// Normalises an accepted path (drops a leading '/'). Returns false if the
// path is not accepted by the check given.
bool firmware_path_normalise(const char *path, bool (*check)(const char *), char *out, size_t out_len);

// The file exists and can be opened.
bool firmware_file_exists(const char *path);

// Reads the build marker (e.g. "2026-12-04-837-6174d3f1") embedded in a
// UF2 file's firmware image. Each firmware build contains it exactly once.
// Results are cached by path and size, so repeat calls are cheap. Returns
// false if the file cannot be read or holds no marker.
#define M65_BUILD_MARKER_MAX 32u
bool firmware_uf2_build(const char *path, char *out, size_t out_len);

// Finds a build marker in a buffer; *end_out is the offset just past it.
// A match must be followed by a byte that ends it within the buffer.
// Exposed for tests.
bool firmware_find_build_marker(const uint8_t *buf, size_t len, char *out, size_t out_len);

typedef bool (*firmware_file_cb_t)(const char *path, uint32_t size,
                                   const storage_timestamp_t *modified, void *ctx);

// Calls cb for every installable .uf2 on the card, folder by folder (top
// level, FIRMWARE/, DOWNLOADS/). cb returning false stops early. Returns the
// number of files reported.
unsigned firmware_files_list(firmware_file_cb_t cb, void *ctx);
