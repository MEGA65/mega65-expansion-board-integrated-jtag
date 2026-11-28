#include "clock.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "pico/stdlib.h"
#include "pico/aon_timer.h"

#ifndef M65_WIFI_SUPPORTED
#define M65_WIFI_SUPPORTED 0
#endif

#if M65_WIFI_SUPPORTED
#include "lwip/apps/sntp.h"
#endif

#if M65_USE_FATFS
#include "ff.h"
#endif

#define CLOCK_DEFAULT_NTP_SERVER "pool.ntp.org"
#define CLOCK_DEFAULT_TIMEZONE   "UTC"

static char ntp_server[64] = CLOCK_DEFAULT_NTP_SERVER;
static char timezone_setting[64] = CLOCK_DEFAULT_TIMEZONE;
static uint8_t sync_mask = CLOCK_SYNC_ALL;

static clock_source_t last_source = CLOCK_SOURCE_NONE;
static bool ever_set;
static uint64_t last_set_us;
static bool ntp_ever_synced;
static uint64_t ntp_synced_us;
static bool clock_running;

#if M65_WIFI_SUPPORTED
static bool sntp_running;
static bool network_was_up;
#endif

static void apply_timezone_env(void)
{
    const char *rule = clock_zone_resolve(timezone_setting);
    setenv("TZ", rule ? rule : "UTC0", 1);
    tzset();
}

static bool ntp_wanted(void)
{
    return (sync_mask & CLOCK_SYNC_NTP) && ntp_server[0];
}

static bool ntp_fresh(void)
{
    if (!(sync_mask & CLOCK_SYNC_NTP) || !ntp_ever_synced) return false;
    return (time_us_64() - ntp_synced_us) < (uint64_t)CLOCK_NTP_FRESH_SECONDS * 1000000ull;
}

static void write_clock(clock_local_t local)
{
    struct timespec ts = { .tv_sec = (time_t)local, .tv_nsec = 0 };
    if (clock_running) {
        if (!aon_timer_set_time(&ts)) clock_running = aon_timer_start(&ts);
    } else {
        clock_running = aon_timer_start(&ts);
    }
}

void clock_init(void)
{
    apply_timezone_env();
    // The always-on timer can survive a soft reset (ATZ, firmware update) on
    // the Pico 2 W; keep its time if it is a plausible current date. The
    // narrow window rejects leftovers such as the 2098 dates older firmware
    // produced from a timer that was never started.
    if (aon_timer_is_running()) {
        struct timespec ts;
        if (aon_timer_get_time(&ts) && (clock_local_t)ts.tv_sec >= CLOCK_FALLBACK_LOCAL &&
            (clock_local_t)ts.tv_sec < clock_from_fields(2060, 1, 1, 0, 0, 0)) {
            clock_running = true;
            last_source = CLOCK_SOURCE_RETAINED;
            return;
        }
    }
    write_clock(CLOCK_FALLBACK_LOCAL);
}

clock_local_t clock_now(void)
{
    struct timespec ts;
    if (clock_running && aon_timer_get_time(&ts)) return (clock_local_t)ts.tv_sec;
    return CLOCK_FALLBACK_LOCAL;
}

clock_set_result_t clock_set(clock_local_t local, clock_source_t source)
{
    clock_set_result_t r = clock_policy(source, sync_mask, ntp_fresh());
    if (r != CLOCK_SET_APPLIED) return r;
    write_clock(local);
    last_source = source;
    ever_set = true;
    last_set_us = time_us_64();
    if (source == CLOCK_SOURCE_NTP) {
        ntp_ever_synced = true;
        ntp_synced_us = last_set_us;
    }
    return r;
}

void m65_clock_sntp_set_utc(uint32_t utc_seconds)
{
    time_t utc = (time_t)utc_seconds;
    struct tm tm;
    if (!localtime_r(&utc, &tm)) return;
    clock_set(clock_from_fields(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                                tm.tm_hour, tm.tm_min, tm.tm_sec),
              CLOCK_SOURCE_NTP);
}

#if M65_USE_FATFS
// FatFs asks for the time whenever it stamps a file or directory.
DWORD get_fattime(void)
{
    return (DWORD)clock_fat_time(clock_now());
}
#endif

#if M65_WIFI_SUPPORTED
static void sntp_start_now(void)
{
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, ntp_server);
    sntp_init();
    sntp_running = true;
}

static void sntp_stop_now(void)
{
    if (sntp_running) sntp_stop();
    sntp_running = false;
}
#endif

void clock_poll(bool network_up)
{
#if M65_WIFI_SUPPORTED
    bool want = network_up && ntp_wanted();
    if (want && !sntp_running) sntp_start_now();
    else if (!want && sntp_running) sntp_stop_now();
    network_was_up = network_up;
#else
    (void)network_up;
#endif
}

bool clock_ntp_sync_now(void)
{
#if M65_WIFI_SUPPORTED
    if (!network_was_up || !ntp_wanted()) return false;
    // Restarting the client sends a fresh request straight away.
    sntp_stop_now();
    sntp_start_now();
    return true;
#else
    return false;
#endif
}

void clock_settings_reset_defaults(void)
{
#if M65_WIFI_SUPPORTED
    sntp_stop_now();   // clock_poll restarts it with the new settings
#endif
    snprintf(ntp_server, sizeof ntp_server, "%s", CLOCK_DEFAULT_NTP_SERVER);
    snprintf(timezone_setting, sizeof timezone_setting, "%s", CLOCK_DEFAULT_TIMEZONE);
    sync_mask = CLOCK_SYNC_ALL;
    apply_timezone_env();
}

bool clock_set_ntp_server(const char *server)
{
    if (!clock_ntp_server_valid(server)) return false;
    if (strcmp(server, ntp_server) == 0) return true;
#if M65_WIFI_SUPPORTED
    sntp_stop_now();   // lwIP keeps a pointer to the name; restart with the new one
#endif
    snprintf(ntp_server, sizeof ntp_server, "%s", server);
    ntp_ever_synced = false;
    return true;
}

bool clock_set_timezone(const char *setting)
{
    if (!setting || strlen(setting) >= sizeof timezone_setting) return false;
    const clock_zone_t *z = clock_zone_find(setting);
    if (z) {
        snprintf(timezone_setting, sizeof timezone_setting, "%s", z->name);  // canonical case
    } else if (clock_zone_resolve(setting)) {
        snprintf(timezone_setting, sizeof timezone_setting, "%s", setting);
    } else {
        return false;
    }
    apply_timezone_env();
    // Re-convert from UTC on the next NTP reply rather than waiting an hour.
    if (ntp_ever_synced) clock_ntp_sync_now();
    return true;
}

void clock_set_sync_mask(uint8_t mask)
{
    sync_mask = mask & CLOCK_SYNC_ALL;
    // clock_poll starts or stops NTP to match.
}

const char *clock_ntp_server(void) { return ntp_server; }
const char *clock_timezone(void) { return timezone_setting; }
uint8_t clock_sync_mask(void) { return sync_mask; }
clock_source_t clock_last_source(void) { return last_source; }

static uint32_t seconds_since(bool valid, uint64_t at_us)
{
    if (!valid) return UINT32_MAX;
    uint64_t s = (time_us_64() - at_us) / 1000000ull;
    return s > 0xfffffffeull ? 0xfffffffeu : (uint32_t)s;
}

uint32_t clock_seconds_since_set(void) { return seconds_since(ever_set, last_set_us); }
uint32_t clock_seconds_since_ntp(void) { return seconds_since(ntp_ever_synced, ntp_synced_us); }

const char *clock_ntp_state(void)
{
#if M65_WIFI_SUPPORTED
    if (!ntp_wanted()) return "off";
    if (ntp_fresh()) return "synced";
    return "waiting";
#else
    return "unsupported";
#endif
}

bool clock_settings_load_kv(const char *key, const char *value)
{
    if (strcasecmp(key, "ntp_server") == 0 || strcasecmp(key, "ntp") == 0) {
        clock_set_ntp_server(value);
        return true;
    }
    if (strcasecmp(key, "timezone") == 0 || strcasecmp(key, "tz") == 0) {
        clock_set_timezone(value);
        return true;
    }
    if (strcasecmp(key, "time_sync") == 0 || strcasecmp(key, "timesync") == 0) {
        uint8_t mask;
        if (clock_sync_parse(value, &mask)) clock_set_sync_mask(mask);
        return true;
    }
    return false;
}

int clock_settings_format(char *out, size_t out_len)
{
    char sync[32];
    clock_sync_format(sync_mask, sync, sizeof sync);
    return snprintf(out, out_len, "ntp_server=%s\ntimezone=%s\ntime_sync=%s\n",
                    ntp_server, timezone_setting, sync);
}

static void format_ago(uint32_t s, char *out, size_t out_len)
{
    if (s == UINT32_MAX) snprintf(out, out_len, "never");
    else snprintf(out, out_len, "%lu", (unsigned long)s);
}

void clock_status(char *out, size_t out_len)
{
    char now[24], sync[32], set_ago[16], ntp_ago[16];
    clock_format_datetime(clock_now(), now, sizeof now);
    clock_sync_format(sync_mask, sync, sizeof sync);
    format_ago(clock_seconds_since_set(), set_ago, sizeof set_ago);
    format_ago(clock_seconds_since_ntp(), ntp_ago, sizeof ntp_ago);
    snprintf(out, out_len,
             "time=\"%s\" source=%s set_ago=%s sync=%s ntp=%s ntp_server=%s ntp_ago=%s tz=%s",
             now, clock_source_name(last_source), set_ago, sync,
             clock_ntp_state(), ntp_server, ntp_ago, timezone_setting);
}

int clock_status_json(char *out, size_t out_len, bool include_zones)
{
    char now[24], display[32], sync[32], set_ago[16], ntp_ago[16];
    clock_local_t t = clock_now();
    const char *date_format = clock_zone_date_format(timezone_setting);
    clock_format_datetime(t, now, sizeof now);
    clock_format_display(date_format, t, true, display, sizeof display);
    clock_sync_format(sync_mask, sync, sizeof sync);
    uint32_t s = clock_seconds_since_set();
    uint32_t n = clock_seconds_since_ntp();
    snprintf(set_ago, sizeof set_ago, s == UINT32_MAX ? "null" : "%lu", (unsigned long)s);
    snprintf(ntp_ago, sizeof ntp_ago, n == UINT32_MAX ? "null" : "%lu", (unsigned long)n);
    const char *rule = clock_zone_resolve(timezone_setting);

    // Settings are validated to characters that need no JSON escaping.
    int len = snprintf(out, out_len,
                       "{\"time\":\"%s\",\"time_display\":\"%s\",\"date_format\":\"%s\","
                       "\"source\":\"%s\",\"set_ago\":%s,"
                       "\"sync\":\"%s\",\"ntp_state\":\"%s\",\"ntp_ago\":%s,"
                       "\"ntp_server\":\"%s\",\"timezone\":\"%s\",\"timezone_rule\":\"%s\"",
                       now, display, date_format, clock_source_name(last_source), set_ago,
                       sync, clock_ntp_state(), ntp_ago,
                       ntp_server, timezone_setting, rule ? rule : "");
    if (len < 0 || (size_t)len >= out_len) return -1;
    if (include_zones) {
        int m = snprintf(out + len, out_len - (size_t)len, ",\"zones\":[");
        if (m < 0 || (size_t)(len + m) >= out_len) return -1;
        len += m;
        for (size_t i = 0; i < clock_zone_count(); i++) {
            m = snprintf(out + len, out_len - (size_t)len, "%s\"%s\"",
                         i ? "," : "", clock_zone_at(i)->name);
            if (m < 0 || (size_t)(len + m) >= out_len) return -1;
            len += m;
        }
        m = snprintf(out + len, out_len - (size_t)len, "]");
        if (m < 0 || (size_t)(len + m) >= out_len) return -1;
        len += m;
    }
    int m = snprintf(out + len, out_len - (size_t)len, "}");
    if (m < 0 || (size_t)(len + m) >= out_len) return -1;
    return len + m;
}
