// Country-code helpers for the CYW43 radio, shared by the device backend
// (net_cyw43.cpp) and the host test. Kept free of Pico SDK headers so the
// tests can include it on a PC.
//
// The CYW43 firmware applies the country code when Wi-Fi is first turned on
// (cyw43_ll_wifi_on sends the "country" var) and it then decides which 2.4 GHz
// channels may be used for *transmitting*. The worldwide locale
// (CYW43_COUNTRY_WORLDWIDE = 'X','X') leaves channels 12-14 passive: APs on
// those channels are still heard in a scan (passive beacons), but the chip
// never sends the auth/assoc frames, so joining them hangs until the app's
// timeout — "scan works, connect always times out", and scans are slower
// because 12-14 are only passively dwelled. Country codes for ETSI countries
// (e.g. 'I','T') keep channels 1-13 active.
#pragma once
#include <cstdint>
#include <string>

namespace pd::net::detail {

// Same layout as CYW43_COUNTRY(A, B, REV) in cyw43_country.h:
// A | B << 8 | REV << 16.
constexpr uint32_t country_code(char a, char b, uint8_t rev = 0) {
    return uint32_t(uint8_t(a)) | (uint32_t(uint8_t(b)) << 8) | (uint32_t(rev) << 16);
}

// Worldwide locale: channels 12-14 passive (see the file comment).
constexpr uint32_t COUNTRY_WORLDWIDE = country_code('X', 'X', 0);
// Pod-ium default: Italy (ETSI) — channels 1-13 active, so every European
// 2.4 GHz AP (including ch 12/13 routers) can be joined.
constexpr uint32_t COUNTRY_DEFAULT = country_code('I', 'T', 0);

// Parses a 2-letter code ("IT", "it", "US", ...); anything else yields the
// fallback (pass COUNTRY_DEFAULT to keep the built-in default).
inline uint32_t parse_country(const std::string& s, uint32_t fallback) {
    if (s.size() != 2) return fallback;
    char a = s[0], b = s[1];
    if (a >= 'a' && a <= 'z') a = char(a - 'a' + 'A');
    if (b >= 'a' && b <= 'z') b = char(b - 'a' + 'A');
    if (!((a >= 'A' && a <= 'Z') && (b >= 'A' && b <= 'Z'))) return fallback;
    return country_code(a, b, 0);
}

// "IT" for country_code('I','T',0).
inline std::string country_string(uint32_t code) {
    std::string s;
    s += char(code & 0xFF);
    s += char((code >> 8) & 0xFF);
    return s;
}

}  // namespace pd::net::detail
