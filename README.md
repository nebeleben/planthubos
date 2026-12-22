# PlantHubOS

**Your plants, on your network — no cloud, no account, no app store.**

PlantHubOS is the open firmware: an ESP32 hub for Xiaomi MiFlora plant sensors. Plug it in,
join its setup WiFi once, and it quietly watches your plants for you:

- 🌱 **Plants first** — you track *plants*, not gadgets. Swap a broken
  sensor and the plant's history just continues.
- 📈 **30 days of history** on the device itself — moisture, temperature,
  light and fertility, viewable from any browser on your network.
- 📡 **Rooms out of reach?** Add extra ESP32 *nodes* that relay sensor
  readings back to the hub — battery-powered if you like, updated over the
  air from the hub.
- 🏠 **Home Assistant ready** — turn on MQTT and your plants appear in
  Home Assistant automatically. InfluxDB push included too.
- 🔌 **Works offline** — no internet needed, ever. The hub keeps collecting
  even when your WiFi is down.

## Get it

Grab the latest firmware from the
[Releases](https://github.com/nebeleben/planthubos/releases) page and flash
it to an ESP32 or ESP32-C3 board.

### Which download?

Each release ships three regional builds per chip:

- **eu** — Europe / UK / most of the world, WiFi channels 1–13.
- **us** — United States / Canada, WiFi channels 1–11.
- **jp** — Japan, WiFi channels 1–14.

Pick the one for where you'll actually use the hub — **using the wrong
region's build for your location is a regulatory violation.** You're not
locked in: the region is also changeable later from the hub's own Config
page, and takes effect on the next reboot.

Full flash (first install, ESP32-C3, EU build):

```
esptool --chip esp32c3 write_flash \
  0x0 bootloader-esp32c3.bin \
  0x8000 partition-table-esp32c3.bin \
  0xf000 ota_data_initial-esp32c3.bin \
  0x20000 planthub-esp32c3-eu.bin
```

(Swap `planthub-esp32c3-eu.bin` for the `-us`/`-jp` variant, or the
`esp32` filenames, as needed — `bootloader`/`partition-table`/`ota_data_initial`
don't vary by region, only by chip. The bootloader offset does vary:
`0x0` on ESP32-C3, `0x1000` on classic ESP32 — the release notes carry the
full command for both.)

Then connect to the `PlantHub-XXXX` WiFi it broadcasts and follow the setup
page. Updates after that happen over the air from the hub's own web page.

## Home Assistant

With an MQTT broker connected to Home Assistant (for example the Mosquitto
add-on), enter the broker's address on the hub's Config page. The hub and its
plants then appear on their own under **Settings → Devices → MQTT**:

- **The hub**: whether it is online, its firmware version and a link to its
  web page.
- **Every plant**: temperature, moisture, light, conductivity and battery,
  plus *Last seen* and signal strength.

If a probe goes quiet, its readings turn *unavailable* after 2 hours instead
of showing old numbers; *Last seen* tells you when it was last heard. Several
hubs can share one broker. Deleting a plant on the hub removes it from Home
Assistant.

**Upgrading from v1.0.x:** the plants come back as new devices with new entity
names, and the hub removes its old ones. Point your dashboards and automations
at the new entities. Plant states on MQTT are no longer retained; the new
`planthub/<hub>/plant/<id>/last_seen` topic is. If you
renamed the hub at some point, entries from before the rename can stay behind:
delete the `homeassistant/sensor/planthub_plant_…` topics on the broker by hand.

## InfluxDB

On the Config page, enter your InfluxDB 2 address (`http://host:8086`), org,
bucket and a token with write access. Every 5 minutes the hub writes each plant
that has a probe, with the time the probe measured it:

```
plant,hub=7c4fadd1b69c,hub_name=PlantHub-B69C,plant=3,plant_name=Monstera temp=21.4,moisture=41i,lux=1200i,conductivity=350i,battery=87i,name="Monstera",sensor="C47C8D6A1B2C" 1797867803
```

The tag `hub` is the hub's `hub_id` and `plant` the plant's number, so several
hubs can share one bucket; `hub_name` and `plant_name` are their names, for
labels (an unnamed plant is `Plant 3`). Filter and group by `hub` and `plant`:
a rename starts a new series with the new name, and grouping by the number
keeps a plant's history together. Readings older than 30 minutes aren't
written.

## Building your own integration

The hub answers plain HTTP on your network. Reading needs no login:

- `GET /api/v1/status`: about the hub. Use `hub_id` to recognise it (it never
  changes); `name` changes when the hub is renamed.
- `GET /api/v1/plants`: every plant with `temp` (°C), `moisture` (%), `lux`,
  `conductivity` (µS/cm) and `battery` (%). `last_seen_s` is the age of the
  reading in seconds, and `stale` is `true` once it is 2 hours old or its age is
  unknown.

A value can be `null`, for example shortly after a restart until the probe has
sent it again: keep the last one you had. A plant without a name has
`"name": ""`. Once a minute is often enough to ask.

## Troubleshooting

**WiFi first.** Almost every setup problem is one of these:

- **ESP32 is 2.4 GHz only.** The hub cannot see or join a 5 GHz-only
  network. If your router merges both bands under one name, that's fine —
  just make sure 2.4 GHz is enabled.
- **Hub joins WiFi, but you can't find its page**: it registers with your
  router as `planthub-<name>`: `planthub-xxxx` for a new hub (the last four
  characters of its `PlantHub-XXXX` setup network), or e.g. `planthub-garden`
  once you've named it `garden`. Many routers then answer
  `http://planthub-xxxx.lan` or `http://planthub-xxxx.fritz.box`; if yours
  doesn't, look the hub up by that name in the router's device list.
- **A node never pairs**: usually channels. If your router sits on channel
  12 or 13 and you flashed the **us** build, the node is not allowed to
  transmit there and can never find the hub — use the right region build,
  or set the region on the hub's Config page and re-pair. Pairing also
  wants the node reasonably close to the hub for its first handshake.
- **The setup network (`PlantHub-XXXX`) doesn't appear** after first
  flash: power-cycle once; if it still doesn't, re-run the full first
  install (all four files) rather than just the app image.
- **Locked out or in a weird state?** Three ways back, mildest first:
  - **Can't reach the WiFi settings, but can reach the plug?** Unplug and
    replug power **5 times in a row** (each within ~10 seconds of boot):
    the WiFi settings are cleared and the setup network comes back.
    Everything else — plants, history, pairings — survives. Only real
    power cycles count, so normal reboots and updates can never trigger it.
    (On a *node*, the same gesture clears its role and pairing instead —
    that's a node's way back to the setup network.)
  - **Hold the BOOT button for 10 seconds**: factory reset — WiFi, claim
    and pairings are cleared, your plants and their history survive, and
    the setup network comes back.
  - **From the hub's own page** (claimed hubs only): the Config tab has
    both a *Factory reset* that keeps your plant data and a *Hard factory
    reset* that wipes the hub back to a fresh install.

## License

PlantHubOS is licensed under the [Apache License 2.0](LICENSE).
