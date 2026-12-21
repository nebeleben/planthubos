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
    printf("test_hub_hostname: OK\n");
    return 0;
}
