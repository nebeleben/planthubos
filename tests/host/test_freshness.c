#include <assert.h>
#include <stdio.h>
#include "freshness.h"

int main(void)
{
    uint32_t age = 99;

    /* wall-clock age of a stored reading */
    assert(reading_age(1797867803, 1797860000, &age) && age == 7803);
    assert(reading_age(1797867803, 1797867803, &age) && age == 0);
    assert(reading_age(1797867803, 1797867810, &age) && age == 0);  /* clock stepped back a little */
    assert(!reading_age(0, 1797860000, &age));   /* clock not set: unknown, NOT "0 s old" */

    /* stale from exactly the limit on, like HA's expire_after */
    assert(READING_STALE_AFTER_S == 7200);
    assert(!reading_is_stale(true, 0));
    assert(!reading_is_stale(true, 7199));
    assert(reading_is_stale(true, 7200));
    assert(reading_is_stale(false, 0));          /* never heard, or age unknown */

    printf("test_freshness: OK\n");
    return 0;
}
