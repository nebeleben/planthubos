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
