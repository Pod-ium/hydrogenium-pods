// Host test for the country-code helpers (lib/services/net/src/net_country.h).
// The CYW43 worldwide locale ('X','X') leaves 2.4 GHz channels 12-14 passive:
// APs there are seen in a scan but can never be joined, so connect timed out
// on routers using ch 12/13. Pod-ium defaults to IT (ETSI, ch 1-13 active).
#include <cstdio>
#include <cstdlib>

#include "../lib/services/net/src/net_country.h"

using pd::net::detail::COUNTRY_DEFAULT;
using pd::net::detail::COUNTRY_WORLDWIDE;
using pd::net::detail::country_code;
using pd::net::detail::country_string;
using pd::net::detail::parse_country;

static int g_checks = 0;
#define CHECK(c)                                                          \
    do {                                                                  \
        ++g_checks;                                                       \
        if (!(c)) {                                                       \
            fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); \
            exit(1);                                                      \
        }                                                                 \
    } while (0)

int main() {
    // Layout matches CYW43_COUNTRY(A, B, REV) = A | B<<8 | REV<<16.
    CHECK(country_code('I', 'T', 0) == (uint32_t('I') | (uint32_t('T') << 8)));
    CHECK(country_code('X', 'X', 17) == (uint32_t('X') | (uint32_t('X') << 8) | (17u << 16)));

    // The worldwide locale is passive on ch 12-14 and must not be the default.
    CHECK(COUNTRY_WORLDWIDE == country_code('X', 'X', 0));
    CHECK(COUNTRY_DEFAULT == country_code('I', 'T', 0));
    CHECK(COUNTRY_DEFAULT != COUNTRY_WORLDWIDE);

    // Parsing: 2 letters, case-insensitive; anything else keeps the fallback.
    CHECK(parse_country("IT", COUNTRY_WORLDWIDE) == country_code('I', 'T', 0));
    CHECK(parse_country("it", COUNTRY_WORLDWIDE) == country_code('I', 'T', 0));
    CHECK(parse_country("Us", COUNTRY_WORLDWIDE) == country_code('U', 'S', 0));
    CHECK(parse_country("XX", COUNTRY_DEFAULT) == COUNTRY_WORLDWIDE);
    CHECK(parse_country("", COUNTRY_DEFAULT) == COUNTRY_DEFAULT);
    CHECK(parse_country("I", COUNTRY_DEFAULT) == COUNTRY_DEFAULT);
    CHECK(parse_country("ITA", COUNTRY_DEFAULT) == COUNTRY_DEFAULT);
    CHECK(parse_country("1T", COUNTRY_DEFAULT) == COUNTRY_DEFAULT);
    CHECK(parse_country("I\0T", COUNTRY_DEFAULT) == COUNTRY_DEFAULT);  // embedded NUL: size 3

    // Round trip code -> string.
    CHECK(country_string(COUNTRY_DEFAULT) == "IT");
    CHECK(country_string(COUNTRY_WORLDWIDE) == "XX");
    CHECK(parse_country(country_string(country_code('D', 'E', 0)), COUNTRY_DEFAULT) == country_code('D', 'E', 0));

    printf("ok, %d checks\n", g_checks);
    return 0;
}
