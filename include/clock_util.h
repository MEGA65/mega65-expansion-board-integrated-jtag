#pragma once

// Hardware-free helpers for the Pico's wall clock: date parsing and
// formatting, the built-in timezone table, the time-sync mode set and the
// rule deciding which time source may set the clock. Kept free of Pico SDK
// headers so it can be unit tested on a PC (tests/clock/).

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The clock counts "local seconds": seconds since 1970-01-01 00:00 of local
// wall-clock time, as if local time were UTC. FAT timestamps are local time,
// so this is what files need. Only NTP (which delivers UTC) needs the
// timezone, to convert UTC to local before setting the clock.
typedef int64_t clock_local_t;

// Fallback the clock starts from at power-on, before any source sets it:
// 2026-01-01 00:00:00. Obviously "not set yet" rather than plausible.
#define CLOCK_FALLBACK_LOCAL ((clock_local_t)1767225600)

// Sources that may set the clock.
typedef enum {
    CLOCK_SOURCE_NONE = 0,   // still the power-on fallback
    CLOCK_SOURCE_NTP,
    CLOCK_SOURCE_BROWSER,    // the web page, from the viewer's browser clock
    CLOCK_SOURCE_HOST,       // a host program such as MEGA65 Commander
    CLOCK_SOURCE_MANUAL,     // AT+CLOCK= typed or sent by any program
    CLOCK_SOURCE_RETAINED,   // kept across a soft restart (Pico 2 W)
} clock_source_t;

// Automatic sync sources the user allows (AT+TIMESYNC / web settings).
// AT+CLOCK= is an explicit command and is always accepted.
#define CLOCK_SYNC_NTP     0x01u
#define CLOCK_SYNC_BROWSER 0x02u
#define CLOCK_SYNC_HOST    0x04u
#define CLOCK_SYNC_ALL     (CLOCK_SYNC_NTP | CLOCK_SYNC_BROWSER | CLOCK_SYNC_HOST)
#define CLOCK_SYNC_NONE    0x00u

// NTP keeps priority over browser/host time for this long after a
// successful sync (NTP re-syncs hourly, so this allows a few missed syncs).
#define CLOCK_NTP_FRESH_SECONDS (3u * 3600u)

typedef enum {
    CLOCK_SET_APPLIED = 0,
    CLOCK_SET_IGNORED_DISABLED,   // that source is turned off by the sync mode
    CLOCK_SET_IGNORED_NTP,        // NTP is on and recently synced, so it wins
} clock_set_result_t;

const char *clock_source_name(clock_source_t source);
const char *clock_set_result_name(clock_set_result_t result);

// Decides whether a source may set the clock under the given sync mode.
// ntp_fresh: NTP is enabled and has synced within CLOCK_NTP_FRESH_SECONDS.
clock_set_result_t clock_policy(clock_source_t source, uint8_t sync_mask, bool ntp_fresh);

// Sync mode as text. Accepts "all", "none"/"off"/"disabled", or a list of
// "ntp", "browser", "host" separated by commas, plus or spaces.
bool clock_sync_parse(const char *text, uint8_t *mask_out);
// "all", "none", or e.g. "ntp,host".
void clock_sync_format(uint8_t mask, char *out, size_t out_len);

// Calendar conversion without the C library's timezone state.
clock_local_t clock_from_fields(int year, int month, int day, int hour, int min, int sec);
void clock_to_fields(clock_local_t t, int *year, int *month, int *day,
                     int *hour, int *min, int *sec);

// Parses "YYYY-MM-DD HH:MM:SS" (a 'T' may replace the space; seconds may be
// left out). Rejects impossible dates and years outside 1980..2107, the
// range FAT can store.
bool clock_parse_datetime(const char *text, clock_local_t *out);
// "YYYY-MM-DD HH:MM:SS"; out needs at least 20 bytes.
void clock_format_datetime(clock_local_t t, char *out, size_t out_len);

// FAT timestamp (as returned by get_fattime) for a local time.
uint32_t clock_fat_time(clock_local_t t);

// Built-in timezones: a friendly name and its POSIX TZ rule.
typedef struct {
    const char *name;
    const char *posix;
    const char *date_format;   // e.g. "d/m/Y"; see clock_format_date_fields
} clock_zone_t;

size_t clock_zone_count(void);
const clock_zone_t *clock_zone_at(size_t index);
// Matches a built-in name, case-insensitively.
const clock_zone_t *clock_zone_find(const char *name);
// Sanity check for a user-supplied POSIX TZ rule such as
// "AEST-10AEDT,M10.1.0,M4.1.0/3". Catches typos, not every invalid rule.
bool clock_posix_tz_plausible(const char *rule);
// Resolves a setting to a POSIX rule: a built-in name, or a plausible raw
// rule. Returns NULL if neither.
const char *clock_zone_resolve(const char *setting);

// A setting holds a reasonable NTP server name or IPv4 address.
bool clock_ntp_server_valid(const char *server);

// Date display. A format uses d (day), m (month), Y (year) and literal
// separators, e.g. "d/m/Y" -> 28/11/2026. Used for what the web page shows;
// AT commands and the JSON "time" field stay ISO (YYYY-MM-DD) for programs.
#define CLOCK_DATE_FORMAT_ISO "Y-m-d"
// The region's date format, or ISO for a custom POSIX rule.
const char *clock_zone_date_format(const char *setting);
void clock_format_date_fields(const char *format, int year, int month, int day,
                              char *out, size_t out_len);
// Date plus HH:MM, or HH:MM:SS when seconds is true.
void clock_format_display(const char *format, clock_local_t t, bool seconds,
                          char *out, size_t out_len);
