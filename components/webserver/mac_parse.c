#include "mac_parse.h"
#include <string.h>

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

bool mac_parse_str(const char *s, uint8_t mac[6])
{
    if (!s) return false;
    size_t len = strlen(s);
    bool colons = len == 17;
    if (!colons && len != 12) return false;

    for (int i = 0; i < 6; i++) {
        const char *p = s + i * (colons ? 3 : 2);
        int hi = hex_val(p[0]), lo = hex_val(p[1]);
        if (hi < 0 || lo < 0) return false;
        if (colons && i < 5 && p[2] != ':') return false;
        mac[i] = (uint8_t)((hi << 4) | lo);
    }
    return true;
}
