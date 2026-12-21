#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hub_hostname.h"

static void expect(const char *name, const char *want)
{
    char out[HUB_HOSTNAME_MAX];
    hub_hostname(name, out);
    if (strcmp(out, want) != 0) {
        printf("hub_hostname(\"%s\") = \"%s\", want \"%s\"\n", name, out, want);
        assert(0);
    }
}

int main(void)
{
    expect("PlantHub-B69C", "planthub-b69c");        /* default name: no planthub-planthub- */
    expect("garden", "planthub-garden");              /* operator name */
    expect("Balcony", "planthub-balcony");            /* lower case */
    expect("back_yard", "planthub-back-yard");        /* '_' is not allowed in hostnames */
    expect("planthub_Roof", "planthub-roof");         /* prefix stripped with either separator */
    expect("PlantHubGarden", "planthub-planthubgarden"); /* no separator: not a prefix */
    expect("PlantHub", "planthub");                   /* nothing left after the prefix */
    expect("PlantHub-", "planthub");
    expect("-x-", "planthub-x");                      /* no leading/trailing '-' in the label */
    expect("", "planthub");
    expect("ab cd!", "planthub-abcd");                /* defensive: drop anything else */
    expect("123456789012345", "planthub-123456789012345"); /* 15-char max name fits */
    /* hub id: the WiFi MAC, lower-case hex -- survives a rename */
    char id[HUB_ID_LEN + 1];
    const uint8_t mac[6] = { 0x7c, 0x4f, 0xad, 0xd1, 0xb6, 0x9c };
    hub_id_from_mac(mac, id);
    if (strcmp(id, "7c4fadd1b69c") != 0) { printf("hub id %s\n", id); assert(0); }

    printf("test_hub_hostname: OK\n");
    return 0;
}
