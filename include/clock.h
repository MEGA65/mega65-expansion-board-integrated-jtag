#pragma once

// The Pico's wall clock, used for FAT file timestamps.
//
// The Pico has no battery, so the clock starts at a fixed fallback date at
// power-on (see CLOCK_FALLBACK_LOCAL) and is then set by whichever sources
// the user allows: NTP, the web page's browser clock, a host program such as
// MEGA65 Commander, or AT+CLOCK=. Settings live in AT_SETTINGS.cfg.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "clock_util.h"

void clock_init(void);

// Current local time.
clock_local_t clock_now(void);

// Sets the clock from a source, subject to the sync mode and NTP priority.
clock_set_result_t clock_set(clock_local_t local, clock_source_t source);

// Settings. The setters return false for invalid values and change nothing.
void clock_settings_reset_defaults(void);
bool clock_set_ntp_server(const char *server);
bool clock_set_timezone(const char *setting);   // built-in name or POSIX rule
void clock_set_sync_mask(uint8_t mask);
const char *clock_ntp_server(void);
const char *clock_timezone(void);
uint8_t clock_sync_mask(void);

// AT_SETTINGS.cfg support. load_kv returns true if it recognised the key.
bool clock_settings_load_kv(const char *key, const char *value);
// Appends "ntp_server=...\ntimezone=...\ntime_sync=...\n"; returns length.
int clock_settings_format(char *out, size_t out_len);

// Call often from the main loop; starts/stops NTP as the network comes and goes.
void clock_poll(bool network_up);
// Asks the NTP server again now. False if NTP is off or the network is down.
bool clock_ntp_sync_now(void);

clock_source_t clock_last_source(void);
// Seconds since the clock was last set, or UINT32_MAX if never.
uint32_t clock_seconds_since_set(void);
// Seconds since the last NTP sync, or UINT32_MAX if never.
uint32_t clock_seconds_since_ntp(void);
// "off", "waiting", "synced" or "unsupported".
const char *clock_ntp_state(void);

// One-line status, e.g. for AT+CLOCK?.
void clock_status(char *out, size_t out_len);
// JSON object with the time, source and settings, for the web interface.
// include_zones adds the list of built-in zone names.
int clock_status_json(char *out, size_t out_len, bool include_zones);

// Called by lwIP's SNTP client (see lwipopts.h) with UTC seconds.
void m65_clock_sntp_set_utc(uint32_t utc_seconds);
