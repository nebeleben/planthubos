#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "lineproto.h"

int main(void)
{
    char buf[512]; size_t off = 0;
    lp_point_t p = { .plant_id = 7,
                     .has_temp = 1, .temp_c = 27.3f,
                     .has_moisture = 1, .moisture_pct = 18,
                     .has_lux = 1, .lux = 585,
                     .has_conductivity = 1, .conductivity = 118,
                     .has_battery = 1, .battery_pct = 64,
                     .epoch_s = 1785780419 };
    strcpy(p.name, "Wohnzimmer Palme");
    strcpy(p.sensor_mac12, "80EACA892563");
    assert(lineproto_append(buf, sizeof buf, &off, &p));
    assert(strcmp(buf, "plant,plant=7,plant_name=Wohnzimmer\\ Palme "
                  "temp=27.3,moisture=18i,lux=585i,conductivity=118i,battery=64i,"
                  "name=\"Wohnzimmer Palme\",sensor=\"80EACA892563\" "
                  "1785780419\n") == 0);

    /* no name, no sensor mac -> neither field emitted; partial fields */
    off = 0;
    lp_point_t q = { .plant_id = 3, .has_lux = 1, .lux = 42, .epoch_s = 100 };
    assert(lineproto_append(buf, sizeof buf, &off, &q));
    assert(strcmp(buf, "plant,plant=3,plant_name=Plant\\ 3 lux=42i 100\n") == 0);

    /* appends accumulate */
    assert(lineproto_append(buf, sizeof buf, &off, &q));
    assert(off == 2 * strlen("plant,plant=3,plant_name=Plant\\ 3 lux=42i 100\n"));

    /* nothing set -> rejected */
    off = 0;
    lp_point_t r = { .plant_id = 3, .epoch_s = 100 };
    assert(!lineproto_append(buf, sizeof buf, &off, &r));
    assert(off == 0);

    /* doesn't fit -> rejected, off unchanged */
    char tiny[16]; off = 0;
    assert(!lineproto_append(tiny, sizeof tiny, &off, &q));
    assert(off == 0);

    /* string-field escaping: a double quote in name must not break the line */
    off = 0;
    strcpy(q.name, "a\"b");
    assert(lineproto_append(buf, sizeof buf, &off, &q));
    assert(strstr(buf, "name=\"a\\\"b\"") != NULL);

    /* backslash in a string field is itself escaped */
    off = 0;
    strcpy(q.name, "a\\b");
    assert(lineproto_append(buf, sizeof buf, &off, &q));
    assert(strstr(buf, "name=\"a\\\\b\"") != NULL);

    /* an embedded control char (newline) is replaced with '_', not escaped
     * or passed through -- letting it through would corrupt the line
     * boundary for the rest of the batch. */
    off = 0;
    strcpy(q.name, "a\nb");
    assert(lineproto_append(buf, sizeof buf, &off, &q));
    assert(strstr(buf, "name=\"a_b\"") != NULL);

    /* sensor mac12 string field, alongside name, is comma-separated like any
     * other field and comes after name */
    off = 0;
    strcpy(q.name, "Palme");
    strcpy(q.sensor_mac12, "010203040506");
    assert(lineproto_append(buf, sizeof buf, &off, &q));
    assert(strstr(buf, ",name=\"Palme\",sensor=\"010203040506\" ") != NULL);

    /* hub tag: tells the plants of several hubs in one bucket apart; tags
     * in key order (hub before plant), as InfluxDB recommends */
    off = 0;
    lp_point_t h = { .plant_id = 3, .has_moisture = 1, .moisture_pct = 41, .epoch_s = 100 };
    strcpy(h.hub_id, "7c4fadd1b69c");
    assert(lineproto_append(buf, sizeof buf, &off, &h));
    if (strcmp(buf, "plant,hub=7c4fadd1b69c,plant=3,plant_name=Plant\\ 3 moisture=41i 100\n") != 0) {
        printf("got: %s", buf);
        assert(0);
    }

    /* name tags: hub_name and plant_name next to the ids, so Grafana can
     * label by name while queries keep filtering by number (a rename then
     * adds a series, but grouping by plant still merges them). Tag keys in
     * order: hub, hub_name, plant, plant_name. */
    off = 0;
    lp_point_t t = { .hub_id = "7c4fadd1b69c", .hub_name = "PlantHub-B69C", .plant_id = 3,
                     .has_moisture = 1, .moisture_pct = 41, .epoch_s = 100 };
    strcpy(t.name, "Monstera");
    assert(lineproto_append(buf, sizeof buf, &off, &t));
    if (strcmp(buf, "plant,hub=7c4fadd1b69c,hub_name=PlantHub-B69C,plant=3,plant_name=Monstera "
                    "moisture=41i,name=\"Monstera\" 100\n") != 0) { printf("got: %s", buf); assert(0); }

    /* an unnamed plant is tagged "Plant <id>", as the hub's pages show it
     * (a tag value can't be empty); the space is escaped */
    off = 0;
    t.name[0] = '\0';
    assert(lineproto_append(buf, sizeof buf, &off, &t));
    if (strcmp(buf, "plant,hub=7c4fadd1b69c,hub_name=PlantHub-B69C,plant=3,plant_name=Plant\\ 3 "
                    "moisture=41i 100\n") != 0) { printf("got: %s", buf); assert(0); }

    /* tag escaping: ',', '=' and ' ' get a backslash; '\\' and control
     * characters (a newline would end the line) become '_' */
    off = 0;
    strcpy(t.name, "a,b=c d\\e\nf");
    assert(lineproto_append(buf, sizeof buf, &off, &t));
    if (!strstr(buf, ",plant_name=a\\,b\\=c\\ d_e_f ")) { printf("got: %s", buf); assert(0); }

    /* a 32-byte name of nothing but spaces doubles when escaped and still fits */
    off = 0;
    memset(t.name, ' ', 32); t.name[32] = '\0';
    assert(lineproto_append(buf, sizeof buf, &off, &t));

    /* without hub_name, no hub_name tag (as before) */
    off = 0;
    lp_point_t u = { .plant_id = 3, .has_lux = 1, .lux = 42, .epoch_s = 100 };
    assert(lineproto_append(buf, sizeof buf, &off, &u));
    const char *want = "plant,plant=3,plant_name=Plant\\ 3 ";
    if (strncmp(buf, want, strlen(want)) != 0) { printf("got: %s", buf); assert(0); }

    printf("test_lineproto: OK\n");
    return 0;
}
