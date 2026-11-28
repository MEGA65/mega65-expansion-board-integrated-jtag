// Host-side tests for src/clock_util.c. Run with tests/clock/run.sh.
//
// The timezone checks use the host C library's tzset(), which reads the same
// POSIX rules as newlib's on the Pico, to confirm each built-in rule gives
// the expected UTC offsets either side of daylight saving.

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "clock_util.h"

static int failures;

#define CHECK(cond) do { \
    if (!(cond)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } \
} while (0)

static void check_parse(const char *text, bool ok, const char *expect)
{
    clock_local_t t = 0;
    bool got = clock_parse_datetime(text, &t);
    if (got != ok) {
        fprintf(stderr, "FAIL parse \"%s\": expected %s\n", text, ok ? "ok" : "reject");
        failures++;
        return;
    }
    if (ok && expect) {
        char buf[24];
        clock_format_datetime(t, buf, sizeof buf);
        if (strcmp(buf, expect) != 0) {
            fprintf(stderr, "FAIL parse \"%s\": got %s want %s\n", text, buf, expect);
            failures++;
        }
    }
}

// What m65_clock_sntp_set_utc does on the Pico: UTC -> local via TZ.
static void utc_to_local_text(const char *rule, time_t utc, char *out, size_t len)
{
    setenv("TZ", rule, 1);
    tzset();
    struct tm tm;
    localtime_r(&utc, &tm);
    clock_local_t local = clock_from_fields(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                                            tm.tm_hour, tm.tm_min, tm.tm_sec);
    clock_format_datetime(local, out, len);
}

static void check_zone(const char *zone, const char *utc_text, const char *expect_local)
{
    const char *rule = clock_zone_resolve(zone);
    if (!rule) {
        fprintf(stderr, "FAIL zone %s did not resolve\n", zone);
        failures++;
        return;
    }
    clock_local_t utc_local;
    CHECK(clock_parse_datetime(utc_text, &utc_local));
    char got[24];
    utc_to_local_text(rule, (time_t)utc_local, got, sizeof got);
    if (strcmp(got, expect_local) != 0) {
        fprintf(stderr, "FAIL zone %s at %s UTC: got %s want %s\n", zone, utc_text, got, expect_local);
        failures++;
    }
}

int main(void)
{
    // Parsing and formatting.
    check_parse("2026-11-28 18:46:00", true, "2026-11-28 18:46:00");
    check_parse("2026-11-28T18:46:05", true, "2026-11-28 18:46:05");
    check_parse("2026-11-28 18:46", true, "2026-11-28 18:46:00");
    check_parse("  2024-02-29 00:00:00  ", true, "2024-02-29 00:00:00");
    check_parse("1980-01-01 00:00:00", true, "1980-01-01 00:00:00");
    check_parse("2107-12-31 23:59:59", true, "2107-12-31 23:59:59");
    check_parse("2026-02-29 00:00:00", false, NULL);
    check_parse("2026-13-01 00:00:00", false, NULL);
    check_parse("2026-04-31 00:00:00", false, NULL);
    check_parse("2026-11-28 24:00:00", false, NULL);
    check_parse("1979-12-31 23:59:59", false, NULL);
    check_parse("2108-01-01 00:00:00", false, NULL);
    check_parse("2026-11-28", false, NULL);
    check_parse("2026-11-28 18:46:00 junk", false, NULL);
    check_parse("", false, NULL);

    // Calendar matches the C library's UTC conversion.
    for (time_t t = 315532800; t < 4354819200LL; t += 86400 * 37 + 3601) {
        struct tm tm;
        gmtime_r(&t, &tm);
        clock_local_t mine = clock_from_fields(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                                               tm.tm_hour, tm.tm_min, tm.tm_sec);
        if (mine != (clock_local_t)t) {
            fprintf(stderr, "FAIL calendar at %lld\n", (long long)t);
            failures++;
            break;
        }
    }

    // Fallback date and FAT encoding.
    {
        char buf[24];
        clock_format_datetime(CLOCK_FALLBACK_LOCAL, buf, sizeof buf);
        CHECK(strcmp(buf, "2026-01-01 00:00:00") == 0);
        clock_local_t t;
        CHECK(clock_parse_datetime("2026-11-28 18:46:31", &t));
        uint32_t f = clock_fat_time(t);
        CHECK((f >> 25) == 46);
        CHECK(((f >> 21) & 0xf) == 11);
        CHECK(((f >> 16) & 0x1f) == 28);
        CHECK(((f >> 11) & 0x1f) == 18);
        CHECK(((f >> 5) & 0x3f) == 46);
        CHECK((f & 0x1f) == 15);
        // The old bug's value, 2098, must not come out of a fallback clock.
        CHECK((clock_fat_time(CLOCK_FALLBACK_LOCAL) >> 25) + 1980 == 2026);
    }

    // Sync modes.
    {
        uint8_t m = 0;
        char buf[32];
        CHECK(clock_sync_parse("all", &m) && m == CLOCK_SYNC_ALL);
        CHECK(clock_sync_parse("none", &m) && m == CLOCK_SYNC_NONE);
        CHECK(clock_sync_parse("Disabled", &m) && m == CLOCK_SYNC_NONE);
        CHECK(clock_sync_parse("ntp", &m) && m == CLOCK_SYNC_NTP);
        CHECK(clock_sync_parse("browser", &m) && m == CLOCK_SYNC_BROWSER);
        CHECK(clock_sync_parse("host", &m) && m == CLOCK_SYNC_HOST);
        CHECK(clock_sync_parse("ntp,host", &m) && m == (CLOCK_SYNC_NTP | CLOCK_SYNC_HOST));
        CHECK(clock_sync_parse("NTP + Browser", &m) && m == (CLOCK_SYNC_NTP | CLOCK_SYNC_BROWSER));
        CHECK(!clock_sync_parse("ntp,bogus", &m));
        CHECK(!clock_sync_parse("", &m));
        clock_sync_format(CLOCK_SYNC_ALL, buf, sizeof buf); CHECK(strcmp(buf, "all") == 0);
        clock_sync_format(CLOCK_SYNC_NONE, buf, sizeof buf); CHECK(strcmp(buf, "none") == 0);
        clock_sync_format(CLOCK_SYNC_NTP | CLOCK_SYNC_HOST, buf, sizeof buf); CHECK(strcmp(buf, "ntp,host") == 0);
        clock_sync_format(CLOCK_SYNC_BROWSER | CLOCK_SYNC_HOST, buf, sizeof buf); CHECK(strcmp(buf, "browser,host") == 0);
        clock_sync_format(CLOCK_SYNC_NTP | CLOCK_SYNC_BROWSER, buf, sizeof buf); CHECK(strcmp(buf, "ntp,browser") == 0);
        clock_sync_format(CLOCK_SYNC_HOST, buf, sizeof buf); CHECK(strcmp(buf, "host") == 0);
        for (uint8_t i = 0; i <= CLOCK_SYNC_ALL; i++) {
            clock_sync_format(i, buf, sizeof buf);
            CHECK(clock_sync_parse(buf, &m) && m == i);
        }
    }

    // Which source wins.
    CHECK(clock_policy(CLOCK_SOURCE_MANUAL, CLOCK_SYNC_NONE, true) == CLOCK_SET_APPLIED);
    CHECK(clock_policy(CLOCK_SOURCE_NTP, CLOCK_SYNC_ALL, false) == CLOCK_SET_APPLIED);
    CHECK(clock_policy(CLOCK_SOURCE_NTP, CLOCK_SYNC_HOST, false) == CLOCK_SET_IGNORED_DISABLED);
    CHECK(clock_policy(CLOCK_SOURCE_BROWSER, CLOCK_SYNC_ALL, false) == CLOCK_SET_APPLIED);
    CHECK(clock_policy(CLOCK_SOURCE_BROWSER, CLOCK_SYNC_ALL, true) == CLOCK_SET_IGNORED_NTP);
    CHECK(clock_policy(CLOCK_SOURCE_HOST, CLOCK_SYNC_ALL, true) == CLOCK_SET_IGNORED_NTP);
    CHECK(clock_policy(CLOCK_SOURCE_HOST, CLOCK_SYNC_HOST, true) == CLOCK_SET_APPLIED);
    CHECK(clock_policy(CLOCK_SOURCE_HOST, CLOCK_SYNC_NTP, false) == CLOCK_SET_IGNORED_DISABLED);
    CHECK(clock_policy(CLOCK_SOURCE_BROWSER, CLOCK_SYNC_HOST, false) == CLOCK_SET_IGNORED_DISABLED);
    CHECK(clock_policy(CLOCK_SOURCE_BROWSER, CLOCK_SYNC_NONE, false) == CLOCK_SET_IGNORED_DISABLED);

    // Zone table: names, raw rules, rejects.
    CHECK(clock_zone_find("australia/melbourne") != NULL);
    CHECK(strcmp(clock_zone_resolve("Australia/Melbourne"), "AEST-10AEDT,M10.1.0,M4.1.0/3") == 0);
    CHECK(clock_zone_resolve("AEST-10AEDT,M10.1.0,M4.1.0/3") != NULL);
    CHECK(clock_zone_resolve("Asia/Kathmandu") == NULL);
    CHECK(clock_zone_resolve("nonsense") == NULL);
    CHECK(clock_zone_resolve("EST5EDT,M3.2.0,M11.1.0") != NULL);
    CHECK(clock_zone_resolve("rm -rf /") == NULL);

    // Each rule gives the right local time in summer and winter.
    check_zone("UTC",                 "2026-07-01 12:00:00", "2026-07-01 12:00:00");
    check_zone("Australia/Melbourne", "2026-11-28 07:46:00", "2026-11-28 18:46:00");
    check_zone("Australia/Melbourne", "2026-07-01 00:00:00", "2026-07-01 10:00:00");
    check_zone("Australia/Melbourne", "2026-04-04 15:59:59", "2026-04-05 02:59:59");
    check_zone("Australia/Melbourne", "2026-04-04 16:00:00", "2026-04-05 02:00:00");
    check_zone("Australia/Brisbane",  "2026-11-28 07:46:00", "2026-11-28 17:46:00");
    check_zone("Australia/Adelaide",  "2026-11-28 07:46:00", "2026-11-28 18:16:00");
    check_zone("Australia/Darwin",    "2026-11-28 07:46:00", "2026-11-28 17:16:00");
    check_zone("Australia/Perth",     "2026-11-28 07:46:00", "2026-11-28 15:46:00");
    check_zone("Pacific/Auckland",    "2026-11-28 07:46:00", "2026-11-28 20:46:00");
    check_zone("Pacific/Auckland",    "2026-07-01 00:00:00", "2026-07-01 12:00:00");
    check_zone("Europe/London",       "2026-07-01 12:00:00", "2026-07-01 13:00:00");
    check_zone("Europe/London",       "2026-12-01 12:00:00", "2026-12-01 12:00:00");
    check_zone("Europe/Berlin",       "2026-07-01 12:00:00", "2026-07-01 14:00:00");
    check_zone("Europe/Berlin",       "2026-12-01 12:00:00", "2026-12-01 13:00:00");
    check_zone("Europe/Helsinki",     "2026-07-01 12:00:00", "2026-07-01 15:00:00");
    check_zone("Asia/Kolkata",        "2026-07-01 12:00:00", "2026-07-01 17:30:00");
    check_zone("Asia/Tokyo",          "2026-07-01 12:00:00", "2026-07-01 21:00:00");
    check_zone("America/New_York",    "2026-07-01 12:00:00", "2026-07-01 08:00:00");
    check_zone("America/New_York",    "2026-12-01 12:00:00", "2026-12-01 07:00:00");
    check_zone("America/Los_Angeles", "2026-07-01 12:00:00", "2026-07-01 05:00:00");
    check_zone("America/Phoenix",     "2026-07-01 12:00:00", "2026-07-01 05:00:00");
    check_zone("America/St_Johns",    "2026-07-01 12:00:00", "2026-07-01 09:30:00");
    check_zone("America/Sao_Paulo",   "2026-07-01 12:00:00", "2026-07-01 09:00:00");
    check_zone("Pacific/Honolulu",    "2026-07-01 12:00:00", "2026-07-01 02:00:00");

    // Every built-in rule parses (tzset falls back to UTC with no name when
    // it cannot read a rule, so check the zone abbreviation came through).
    for (size_t i = 0; i < clock_zone_count(); i++) {
        const clock_zone_t *z = clock_zone_at(i);
        CHECK(clock_posix_tz_plausible(z->posix));
        setenv("TZ", z->posix, 1);
        tzset();
        if (strncmp(tzname[0], z->posix, strlen(tzname[0])) != 0 || !tzname[0][0]) {
            fprintf(stderr, "FAIL zone %s rule %s not parsed (tzname=%s)\n", z->name, z->posix, tzname[0]);
            failures++;
        }
    }

    // Region date formats.
    {
        char buf[32];
        clock_local_t t;
        CHECK(clock_parse_datetime("2026-11-08 07:05:09", &t));
        clock_format_display(clock_zone_date_format("Australia/Melbourne"), t, true, buf, sizeof buf);
        CHECK(strcmp(buf, "08/11/2026 07:05:09") == 0);
        clock_format_display(clock_zone_date_format("America/New_York"), t, false, buf, sizeof buf);
        CHECK(strcmp(buf, "11/08/2026 07:05") == 0);
        clock_format_display(clock_zone_date_format("Europe/Berlin"), t, false, buf, sizeof buf);
        CHECK(strcmp(buf, "08.11.2026 07:05") == 0);
        clock_format_display(clock_zone_date_format("Asia/Tokyo"), t, false, buf, sizeof buf);
        CHECK(strcmp(buf, "2026/11/08 07:05") == 0);
        clock_format_display(clock_zone_date_format("UTC"), t, true, buf, sizeof buf);
        CHECK(strcmp(buf, "2026-11-08 07:05:09") == 0);
        // A custom POSIX rule has no region, so dates stay ISO.
        clock_format_display(clock_zone_date_format("AEST-10AEDT,M10.1.0,M4.1.0/3"), t, false, buf, sizeof buf);
        CHECK(strcmp(buf, "2026-11-08 07:05") == 0);
        clock_format_date_fields("d/m/Y", 2026, 1, 2, buf, sizeof buf);
        CHECK(strcmp(buf, "02/01/2026") == 0);
        clock_format_date_fields("d/m/Y", 2026, 1, 2, buf, 6);   // truncates safely
        CHECK(strlen(buf) < 6);
        for (size_t i = 0; i < clock_zone_count(); i++) {
            const char *f = clock_zone_at(i)->date_format;
            CHECK(f && strchr(f, 'd') && strchr(f, 'm') && strchr(f, 'Y') && strlen(f) == 5);
        }
    }

    // NTP server names.
    CHECK(clock_ntp_server_valid("pool.ntp.org"));
    CHECK(clock_ntp_server_valid("au.pool.ntp.org"));
    CHECK(clock_ntp_server_valid("192.168.1.1"));
    CHECK(!clock_ntp_server_valid(""));
    CHECK(!clock_ntp_server_valid("bad host"));
    CHECK(!clock_ntp_server_valid("-x.org"));

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("clock_util: all tests passed (%zu zones)\n", clock_zone_count());
    return 0;
}
