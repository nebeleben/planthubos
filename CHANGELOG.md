# Changelog

## 1.3.0

- **The hub no longer creates plants by itself.** A new sensor shows up on
  the Probes tab, unassigned, until you give it to a plant: create the plant
  on the Plants tab and pick its probe there. Plants you already have stay
  as they are. An unassigned probe is not recorded and not sent to MQTT or
  InfluxDB.
- Probes tab: each probe shows the plant it belongs to, and can be deleted
  (`DELETE /api/v1/sensors/{mac}`). Deleting removes its name and its plant
  assignment; the plant and its history stay. A probe still in range comes
  back unassigned the next time it is heard.
- History now fits 16 plants. 15-minute readings are kept for 8 days (they
  were kept for 30, but only the Day view ever used them); hourly values are
  kept for 30 days as before, so the Week and Month views are unchanged. The
  first start after the update converts the stored history, keeping the
  newest 8 days of 15-minute readings.
- Fix: giving a plant its probe from the web page (Plants or Probes tab)
  failed. `POST /api/v1/plants/{id}/probe` now also takes the address as the
  hub prints it (`80:EA:CA:89:15:AC`), not only as 12 digits.
- Fix: the battery level of MiFlora probes was never shown. The hub asked
  the probe for it in a form the probe does not answer. It is read once a
  day. Nodes that are always on read it too, for the probes they hear, so a
  probe out of the hub's reach shows it as well; update the nodes from the
  Nodes tab to get this. Nodes in a battery mode do not read it.
- Fix: with more than 12 plants the history storage filled up and the hub
  silently stopped recording history for every plant.
- A new plant is refused when the hub is full: the Plants tab shows how many
  plants the hub holds ("3 of 16 plants"), `GET /api/v1/plants` carries
  `max`, and `POST /api/v1/plants` answers `409` (16 plants) or `507` (no
  room for its history).

## 1.2.2

- Plants tab: a sensor not heard since a restart reads "not heard since
  restart" instead of "not heard yet" when the plant has data.
- Hub page: at night the logo takes the colour of the "PlantHub" title (it
  could show black in Safari).

## 1.2.1

- Fix: after a restart the hub no longer blanks values it hasn't heard again
  yet. Each plant shows its last known values (also in `GET /api/v1/plants`),
  and a sensor not heard since the restart reads "not heard since restart"
  with the age of its last data, instead of "awaiting first reading".
- Hub page: the new PlantHub logo in the header (it follows day/night) and
  as the browser-tab icon.
- Case: the new PlantHub logo (a sprout growing out of the hub) replaces the
  leaf on the hood front. Reprint `hood.stl` (and `hood_logo.stl`) only if you
  want the new logo; everything else is unchanged.

## 1.2.0

- InfluxDB: every point carries the tag `hub` (the hub's `hub_id`), so several
  hubs can share one bucket. **Existing data has no `hub` tag**: queries that
  group by tags see old and new points as separate series.
- InfluxDB: the tags `hub_name` and `plant_name` carry the names, for labels in
  Grafana. Filter by `hub` and `plant`, which never change.

## 1.1.0

**Home Assistant: please read before updating.** Your plants come back as new
devices with new entity names, and the hub removes its old ones. Point your
dashboards and automations at the new entities. The README's Home Assistant
section has the details.

- Home Assistant shows the hub as a device of its own, with online status,
  firmware version and a link to its web page.
- Every plant gets *Last seen* and signal strength. If a probe goes quiet, its
  readings turn *unavailable* after 2 hours instead of showing old numbers.
- Several hubs can share one MQTT broker without overwriting each other's plants.
- Creating, renaming or deleting a plant shows up in Home Assistant within
  seconds.
- Plant states on MQTT are no longer retained; the new `last_seen` topic is.
- The hub registers with your router as `planthub-<name>` instead of `planthub`,
  so several hubs can be told apart. **An old `planthub.lan` bookmark stops
  working**: use the new name.
- Setup now ends with an address that works. Before, it told you to open
  `planthub.local`, which never did.
- For your own integrations: a permanent `hub_id` in `/api/v1/status` and a
  `stale` flag for every plant in `/api/v1/plants`.
- With the hub's clock not set, a reading from before a restart no longer claims
  to be "just now".
- New: a weatherproof case to print yourself, in `hardware/enclosure`.

## 1.0.0

First release.
