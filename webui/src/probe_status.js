// What the dashboard says about a plant's probe, from a GET /api/v1/plants row.
//   none    -- no probe assigned
//   live    -- heard since the hub's restart (rssi known)
//   quiet   -- not heard since the restart, but the plant has data: the hub
//              shows its last history values (the registry is RAM-only, so
//              after a reboot every probe is "not heard" until it reports)
//   pending -- assigned, and no data at all yet: awaiting a first reading
const VALUES = ['temp', 'moisture', 'lux', 'conductivity', 'battery']

export function probeStatus(plant) {
  const p = plant.probe
  if (!p) return { kind: 'none' }
  if (p.rssi != null) return { kind: 'live' }
  const hasData = plant.last_seen_s != null || VALUES.some((k) => plant[k] != null)
  return { kind: hasData ? 'quiet' : 'pending' }
}

function fmtAge(ageS) {
  if (ageS == null) return 'never'
  if (ageS < 90) return `${ageS}s ago`
  if (ageS < 5400) return `${Math.round(ageS / 60)}m ago`
  return `${Math.round(ageS / 3600)}h ago`
}

// The label of one probe in the Plants tab's dropdown for this plant.
// sensors: GET /api/v1/sensors, i.e. the probes heard since the restart.
// A probe not among them can only be this plant's own (the dropdown adds it):
// "not heard since restart" if the plant has data, "not heard yet" if none.
export function probeOptionLabel(mac, plant, sensors) {
  const s = sensors.find((x) => x.mac === mac)
  if (!s) {
    const quiet = plant.probe?.mac === mac && probeStatus(plant).kind === 'quiet'
    return `${mac} · ${quiet ? 'not heard since restart' : 'not heard yet'}`
  }
  const owner = s.plant_id != null && s.plant_id !== plant.id ? ` · on ${s.owner_label}` : ''
  return `${s.name || s.mac} · ${fmtAge(s.last_seen_s)}${owner}`
}
