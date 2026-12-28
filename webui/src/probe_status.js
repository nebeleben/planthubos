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

// The Probes tab's collapsed row: which plant a probe belongs to. sensor is
// a GET /api/v1/sensors row, plants the GET /api/v1/plants list. null means
// "unassigned": no plant, or a plant that is not in the list (any more).
export function probePlantLabel(sensor, plants) {
  if (sensor.plant_id == null) return null
  const p = plants.find((x) => x.id === sensor.plant_id)
  if (!p) return null
  return p.name || `Plant ${p.id}`
}

// The Plants tab's count line. max comes from GET /api/v1/plants. At max the
// hub refuses a new plant, so the tab says why instead of letting the button
// fail.
export function plantCapLine(count, max) {
  const full = count >= max
  const text = `${count} of ${max} plants` + (full ? '. The hub is full: delete a plant to add another.' : '')
  return { text, full }
}
