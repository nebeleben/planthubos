# Changelog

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
- New: downloads for the ESP32-C5. A C5 used as a node can only be updated over
  the air by a hub that is a C5 too; otherwise update it over USB.
- New: a weatherproof case to print yourself, in `hardware/enclosure`.

## 1.0.0

First release.
