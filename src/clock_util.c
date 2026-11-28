#include "clock_util.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

// Zone names are labels only; the rules use plain alphabetic abbreviations
// rather than "<+03>" style quoting so newlib's tzset() parses every one.
static const clock_zone_t zones[] = {
    { "UTC",                  "UTC0" },
    { "Europe/London",        "GMT0BST,M3.5.0/1,M10.5.0" },
    { "Europe/Dublin",        "GMT0IST,M3.5.0/1,M10.5.0" },
    { "Europe/Lisbon",        "WET0WEST,M3.5.0/1,M10.5.0" },
    { "Europe/Amsterdam",     "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Berlin",        "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Brussels",      "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Copenhagen",    "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Madrid",        "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Oslo",          "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Paris",         "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Prague",        "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Rome",          "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Stockholm",     "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Vienna",        "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Warsaw",        "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Zurich",        "CET-1CEST,M3.5.0,M10.5.0/3" },
    { "Europe/Athens",        "EET-2EEST,M3.5.0/3,M10.5.0/4" },
    { "Europe/Helsinki",      "EET-2EEST,M3.5.0/3,M10.5.0/4" },
    { "Europe/Kyiv",          "EET-2EEST,M3.5.0/3,M10.5.0/4" },
    { "Europe/Istanbul",      "TRT-3" },
    { "Europe/Moscow",        "MSK-3" },
    { "Africa/Lagos",         "WAT-1" },
    { "Africa/Johannesburg",  "SAST-2" },
    { "Africa/Nairobi",       "EAT-3" },
    { "Asia/Dubai",           "GST-4" },
    { "Asia/Kolkata",         "IST-5:30" },
    { "Asia/Bangkok",         "ICT-7" },
    { "Asia/Jakarta",         "WIB-7" },
    { "Asia/Singapore",       "SGT-8" },
    { "Asia/Hong_Kong",       "HKT-8" },
    { "Asia/Shanghai",        "CST-8" },
    { "Asia/Taipei",          "CST-8" },
    { "Asia/Manila",          "PHT-8" },
    { "Asia/Seoul",           "KST-9" },
    { "Asia/Tokyo",           "JST-9" },
    { "Australia/Perth",      "AWST-8" },
    { "Australia/Darwin",     "ACST-9:30" },
    { "Australia/Adelaide",   "ACST-9:30ACDT,M10.1.0,M4.1.0/3" },
    { "Australia/Brisbane",   "AEST-10" },
    { "Australia/Sydney",     "AEST-10AEDT,M10.1.0,M4.1.0/3" },
    { "Australia/Melbourne",  "AEST-10AEDT,M10.1.0,M4.1.0/3" },
    { "Australia/Canberra",   "AEST-10AEDT,M10.1.0,M4.1.0/3" },
    { "Australia/Hobart",     "AEST-10AEDT,M10.1.0,M4.1.0/3" },
    { "Pacific/Auckland",     "NZST-12NZDT,M9.5.0,M4.1.0/3" },
    { "Pacific/Honolulu",     "HST10" },
    { "America/Anchorage",    "AKST9AKDT,M3.2.0,M11.1.0" },
    { "America/Los_Angeles",  "PST8PDT,M3.2.0,M11.1.0" },
    { "America/Vancouver",    "PST8PDT,M3.2.0,M11.1.0" },
    { "America/Phoenix",      "MST7" },
    { "America/Denver",       "MST7MDT,M3.2.0,M11.1.0" },
    { "America/Chicago",      "CST6CDT,M3.2.0,M11.1.0" },
    { "America/Mexico_City",  "CST6" },
    { "America/New_York",     "EST5EDT,M3.2.0,M11.1.0" },
    { "America/Toronto",      "EST5EDT,M3.2.0,M11.1.0" },
    { "America/Halifax",      "AST4ADT,M3.2.0,M11.1.0" },
    { "America/St_Johns",     "NST3:30NDT,M3.2.0,M11.1.0" },
    { "America/Sao_Paulo",    "BRT3" },
    { "America/Buenos_Aires", "ART3" },
};

static bool name_equal(const char *a, const char *b)
{
    if (!a || !b) return false;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        a++;
        b++;
    }
    return *a == *b;
}

const char *clock_source_name(clock_source_t source)
{
    switch (source) {
    case CLOCK_SOURCE_NTP: return "ntp";
    case CLOCK_SOURCE_BROWSER: return "browser";
    case CLOCK_SOURCE_HOST: return "host";
    case CLOCK_SOURCE_MANUAL: return "manual";
    case CLOCK_SOURCE_RETAINED: return "retained";
    case CLOCK_SOURCE_NONE:
    default: return "none";
    }
}

const char *clock_set_result_name(clock_set_result_t result)
{
    switch (result) {
    case CLOCK_SET_APPLIED: return "applied";
    case CLOCK_SET_IGNORED_DISABLED: return "ignored-source-disabled";
    case CLOCK_SET_IGNORED_NTP: return "ignored-ntp-preferred";
    default: return "unknown";
    }
}

clock_set_result_t clock_policy(clock_source_t source, uint8_t sync_mask, bool ntp_fresh)
{
    switch (source) {
    case CLOCK_SOURCE_MANUAL:
        return CLOCK_SET_APPLIED;
    case CLOCK_SOURCE_NTP:
        return (sync_mask & CLOCK_SYNC_NTP) ? CLOCK_SET_APPLIED : CLOCK_SET_IGNORED_DISABLED;
    case CLOCK_SOURCE_BROWSER:
    case CLOCK_SOURCE_HOST: {
        uint8_t bit = source == CLOCK_SOURCE_BROWSER ? CLOCK_SYNC_BROWSER : CLOCK_SYNC_HOST;
        if (!(sync_mask & bit)) return CLOCK_SET_IGNORED_DISABLED;
        if ((sync_mask & CLOCK_SYNC_NTP) && ntp_fresh) return CLOCK_SET_IGNORED_NTP;
        return CLOCK_SET_APPLIED;
    }
    case CLOCK_SOURCE_RETAINED:
    case CLOCK_SOURCE_NONE:
    default:
        return CLOCK_SET_IGNORED_DISABLED;
    }
}

bool clock_sync_parse(const char *text, uint8_t *mask_out)
{
    if (!text) return false;
    while (isspace((unsigned char)*text)) text++;
    if (!*text) return false;

    if (name_equal(text, "all")) {
        *mask_out = CLOCK_SYNC_ALL;
        return true;
    }
    if (name_equal(text, "none") || name_equal(text, "off") || name_equal(text, "disabled") ||
        name_equal(text, "0")) {
        *mask_out = CLOCK_SYNC_NONE;
        return true;
    }

    uint8_t mask = 0;
    char word[16];
    size_t n = 0;
    for (const char *p = text;; p++) {
        bool sep = *p == 0 || *p == ',' || *p == '+' || *p == '/' || isspace((unsigned char)*p);
        if (!sep) {
            if (n + 1 >= sizeof word) return false;
            word[n++] = *p;
            continue;
        }
        if (n) {
            word[n] = 0;
            if (name_equal(word, "ntp")) mask |= CLOCK_SYNC_NTP;
            else if (name_equal(word, "browser") || name_equal(word, "web")) mask |= CLOCK_SYNC_BROWSER;
            else if (name_equal(word, "host") || name_equal(word, "commander")) mask |= CLOCK_SYNC_HOST;
            else return false;
            n = 0;
        }
        if (*p == 0) break;
    }
    if (!mask) return false;
    *mask_out = mask;
    return true;
}

void clock_sync_format(uint8_t mask, char *out, size_t out_len)
{
    if (!out || !out_len) return;
    mask &= CLOCK_SYNC_ALL;
    if (mask == CLOCK_SYNC_ALL) {
        snprintf(out, out_len, "all");
        return;
    }
    if (mask == CLOCK_SYNC_NONE) {
        snprintf(out, out_len, "none");
        return;
    }
    snprintf(out, out_len, "%s%s%s%s%s",
             (mask & CLOCK_SYNC_NTP) ? "ntp" : "",
             ((mask & CLOCK_SYNC_NTP) && (mask & (CLOCK_SYNC_BROWSER | CLOCK_SYNC_HOST))) ? "," : "",
             (mask & CLOCK_SYNC_BROWSER) ? "browser" : "",
             ((mask & CLOCK_SYNC_BROWSER) && (mask & CLOCK_SYNC_HOST)) ? "," : "",
             (mask & CLOCK_SYNC_HOST) ? "host" : "");
}

// Days since 1970-01-01 for a proleptic Gregorian date (H. Hinnant).
static int64_t days_from_civil(int y, int m, int d)
{
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int64_t yoe = y - era * 400;
    int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void civil_from_days(int64_t z, int *y, int *m, int *d)
{
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    int64_t doe = z - era * 146097;
    int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t yy = yoe + era * 400;
    int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int64_t mp = (5 * doy + 2) / 153;
    int dd = (int)(doy - (153 * mp + 2) / 5 + 1);
    int mm = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int)(yy + (mm <= 2));
    *m = mm;
    *d = dd;
}

static int days_in_month(int year, int month)
{
    static const int dim[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month == 2) {
        bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        return leap ? 29 : 28;
    }
    return dim[month - 1];
}

clock_local_t clock_from_fields(int year, int month, int day, int hour, int min, int sec)
{
    return days_from_civil(year, month, day) * 86400 + hour * 3600 + min * 60 + sec;
}

void clock_to_fields(clock_local_t t, int *year, int *month, int *day,
                     int *hour, int *min, int *sec)
{
    int64_t days = t / 86400;
    int64_t rem = t % 86400;
    if (rem < 0) {
        rem += 86400;
        days--;
    }
    civil_from_days(days, year, month, day);
    *hour = (int)(rem / 3600);
    *min = (int)((rem % 3600) / 60);
    *sec = (int)(rem % 60);
}

static bool read_number(const char **p, int digits, int *out)
{
    int v = 0;
    for (int i = 0; i < digits; i++) {
        if (!isdigit((unsigned char)**p)) return false;
        v = v * 10 + (**p - '0');
        (*p)++;
    }
    *out = v;
    return true;
}

bool clock_parse_datetime(const char *text, clock_local_t *out)
{
    if (!text || !out) return false;
    const char *p = text;
    while (isspace((unsigned char)*p)) p++;

    int year, month, day, hour, min, sec = 0;
    if (!read_number(&p, 4, &year) || *p++ != '-' ||
        !read_number(&p, 2, &month) || *p++ != '-' ||
        !read_number(&p, 2, &day)) {
        return false;
    }
    if (*p != ' ' && *p != 'T' && *p != 't') return false;
    p++;
    if (!read_number(&p, 2, &hour) || *p++ != ':' || !read_number(&p, 2, &min)) return false;
    if (*p == ':') {
        p++;
        if (!read_number(&p, 2, &sec)) return false;
    }
    while (isspace((unsigned char)*p)) p++;
    if (*p) return false;

    if (year < 1980 || year > 2107) return false;
    if (month < 1 || month > 12) return false;
    if (day < 1 || day > days_in_month(year, month)) return false;
    if (hour > 23 || min > 59 || sec > 59) return false;

    *out = clock_from_fields(year, month, day, hour, min, sec);
    return true;
}

void clock_format_datetime(clock_local_t t, char *out, size_t out_len)
{
    int y, mo, d, h, mi, s;
    clock_to_fields(t, &y, &mo, &d, &h, &mi, &s);
    snprintf(out, out_len, "%04d-%02d-%02d %02d:%02d:%02d", y, mo, d, h, mi, s);
}

uint32_t clock_fat_time(clock_local_t t)
{
    int y, mo, d, h, mi, s;
    clock_to_fields(t, &y, &mo, &d, &h, &mi, &s);
    if (y < 1980) {
        y = 1980; mo = 1; d = 1; h = 0; mi = 0; s = 0;
    } else if (y > 2107) {
        y = 2107; mo = 12; d = 31; h = 23; mi = 59; s = 58;
    }
    return ((uint32_t)(y - 1980) << 25) |
           ((uint32_t)mo << 21) |
           ((uint32_t)d << 16) |
           ((uint32_t)h << 11) |
           ((uint32_t)mi << 5) |
           ((uint32_t)s >> 1);
}

size_t clock_zone_count(void)
{
    return sizeof zones / sizeof zones[0];
}

const clock_zone_t *clock_zone_at(size_t index)
{
    return index < clock_zone_count() ? &zones[index] : NULL;
}

const clock_zone_t *clock_zone_find(const char *name)
{
    for (size_t i = 0; i < clock_zone_count(); i++) {
        if (name_equal(zones[i].name, name)) return &zones[i];
    }
    return NULL;
}

bool clock_posix_tz_plausible(const char *rule)
{
    if (!rule) return false;
    size_t len = strlen(rule);
    if (len < 3 || len > 63) return false;
    if (!isalpha((unsigned char)rule[0]) && rule[0] != '<') return false;
    bool digit = false;
    for (const char *p = rule; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (isdigit(c)) {
            digit = true;
        } else if (!isalpha(c) && !strchr("+-:,./<>", c)) {
            return false;
        }
    }
    return digit;
}

const char *clock_zone_resolve(const char *setting)
{
    const clock_zone_t *z = clock_zone_find(setting);
    if (z) return z->posix;
    if (setting && strchr(setting, '/')) {
        // Looks like a region name we do not know, e.g. "Asia/Kathmandu":
        // reject rather than misreading it as a POSIX rule.
        bool has_comma_or_digit = false;
        for (const char *p = setting; *p; p++) {
            if (isdigit((unsigned char)*p) || *p == ',') has_comma_or_digit = true;
        }
        if (!has_comma_or_digit) return NULL;
    }
    return clock_posix_tz_plausible(setting) ? setting : NULL;
}

bool clock_ntp_server_valid(const char *server)
{
    if (!server) return false;
    size_t len = strlen(server);
    if (len < 1 || len > 63) return false;
    if (server[0] == '-' || server[0] == '.') return false;
    for (const char *p = server; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (!isalnum(c) && c != '.' && c != '-') return false;
    }
    return true;
}
