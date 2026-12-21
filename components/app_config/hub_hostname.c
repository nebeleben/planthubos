#include "hub_hostname.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static const char PREFIX[] = "planthub";

void hub_hostname(const char *hub_name, char out[HUB_HOSTNAME_MAX])
{
    const char *p = hub_name ? hub_name : "";
    size_t plen = sizeof(PREFIX) - 1;
    if (strncasecmp(p, PREFIX, plen) == 0 && (p[plen] == '\0' || p[plen] == '-' || p[plen] == '_'))
        p += plen;

    char suffix[HUB_HOSTNAME_MAX - sizeof(PREFIX)] = { 0 };   /* room after "planthub-" */
    size_t n = 0;
    for (; *p && n < sizeof(suffix) - 1; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '_') c = '-';
        if (c == '-' && n == 0) continue;                      /* no leading '-' */
        if (isalnum(c) || c == '-') suffix[n++] = (char)tolower(c);
    }
    while (n > 0 && suffix[n - 1] == '-') suffix[--n] = '\0';  /* no trailing '-' */

    strcpy(out, PREFIX);
    if (n > 0) {
        strcat(out, "-");
        strcat(out, suffix);
    }
}

void hub_id_from_mac(const uint8_t mac[6], char out[HUB_ID_LEN + 1])
{
    snprintf(out, HUB_ID_LEN + 1, "%02x%02x%02x%02x%02x%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}
