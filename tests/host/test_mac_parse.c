#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mac_parse.h"

/* A probe's address in a request body. The API prints addresses with colons
 * ("80:EA:CA:89:15:AC"), and the web UI sends back what it was given, so
 * that form must be accepted, next to the bare 12 digits used in URLs. */
int main(void)
{
    uint8_t mac[6];
    const uint8_t want[6] = { 0x80, 0xEA, 0xCA, 0x89, 0x15, 0xAC };

    assert(mac_parse_str("80:EA:CA:89:15:AC", mac) && memcmp(mac, want, 6) == 0);
    memset(mac, 0, 6);
    assert(mac_parse_str("80EACA8915AC", mac) && memcmp(mac, want, 6) == 0);
    memset(mac, 0, 6);
    assert(mac_parse_str("80:ea:ca:89:15:ac", mac) && memcmp(mac, want, 6) == 0);
    memset(mac, 0, 6);
    assert(mac_parse_str("80eaCA8915ac", mac) && memcmp(mac, want, 6) == 0);

    /* the whole string must be the address */
    assert(!mac_parse_str("", mac));
    assert(!mac_parse_str("80EACA8915A", mac));            /* 11 digits */
    assert(!mac_parse_str("80EACA8915ACF", mac));          /* 13 digits */
    assert(!mac_parse_str("80:EA:CA:89:15", mac));         /* 5 groups */
    assert(!mac_parse_str("80:EA:CA:89:15:AC:", mac));
    assert(!mac_parse_str("80:EA:CA:89:15:AC:00", mac));
    assert(!mac_parse_str("80EACA8915AC/x", mac));
    assert(!mac_parse_str(" 80EACA8915AC", mac));

    /* one form or the other, not a mix; no other separator */
    assert(!mac_parse_str("80:EA:CA:8915AC", mac));
    assert(!mac_parse_str("80EA:CA:89:15:AC", mac));
    assert(!mac_parse_str("80-EA-CA-89-15-AC", mac));
    assert(!mac_parse_str("8:0EA:CA:89:15:AC", mac));

    /* digits only */
    assert(!mac_parse_str("80:EA:CA:89:15:AG", mac));
    assert(!mac_parse_str("80EACA8915AX", mac));
    assert(!mac_parse_str(NULL, mac));

    printf("test_mac_parse: OK\n");
    return 0;
}
