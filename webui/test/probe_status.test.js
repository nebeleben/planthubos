// What the dashboard says about a plant's probe (src/probe_status.js).
import { test } from 'node:test'
import assert from 'node:assert/strict'
import { probeStatus, probePlantLabel, plantCapLine } from '../src/probe_status.js'

const live = { mac: 'AA', rssi: -60, battery: 80, via: null }
const quiet = { mac: 'AA', rssi: null, battery: null, via: null }

test('no probe', () => {
  assert.deepEqual(probeStatus({ probe: null, last_seen_s: 300 }), { kind: 'none' })
})

test('heard since the restart', () => {
  assert.deepEqual(probeStatus({ probe: live, last_seen_s: 5 }), { kind: 'live' })
})

test('heard before, not since the restart: not "awaiting first reading"', () => {
  // after a reboot the hub shows the last history values, with their age
  assert.deepEqual(probeStatus({ probe: quiet, moisture: 11, last_seen_s: 9861 }), { kind: 'quiet' })
  assert.deepEqual(probeStatus({ probe: quiet, moisture: null, lux: 24, last_seen_s: null }), { kind: 'quiet' })
})

test('never any data: awaiting first reading', () => {
  const p = { probe: quiet, temp: null, moisture: null, lux: null, conductivity: null, battery: null, last_seen_s: null }
  assert.deepEqual(probeStatus(p), { kind: 'pending' })
})

// The Plants tab's probe dropdown (src/tabs/plants.jsx): one label per probe.
import { probeOptionLabel } from '../src/probe_status.js'

const MAC = '80:EA:CA:89:2A:0A'
const heard = [{ mac: '80:EA:CA:89:1C:35', name: '', last_seen_s: 6, plant_id: 3, owner_label: 'Plant 3' }]

test('probe heard since the restart: name or mac and its age', () => {
  const plant3 = { id: 3, probe: { mac: '80:EA:CA:89:1C:35', rssi: -40 }, last_seen_s: 6 }
  assert.equal(probeOptionLabel('80:EA:CA:89:1C:35', plant3, heard), '80:EA:CA:89:1C:35 · 6s ago')
})

test('probe heard by another plant says whose it is', () => {
  const plant1 = { id: 1, probe: null, last_seen_s: null }
  assert.equal(probeOptionLabel('80:EA:CA:89:1C:35', plant1, heard), '80:EA:CA:89:1C:35 · 6s ago · on Plant 3')
})

test('own probe not heard since the restart, plant has data: "not heard since restart"', () => {
  const plant1 = { id: 1, probe: { mac: MAC, rssi: null }, moisture: 28, last_seen_s: 2820 }
  assert.equal(probeOptionLabel(MAC, plant1, heard), `${MAC} · not heard since restart`)
})

test('own probe never heard, no data at all: "not heard yet"', () => {
  const fresh = { id: 4, probe: { mac: MAC, rssi: null }, temp: null, moisture: null, lux: null,
                  conductivity: null, battery: null, last_seen_s: null }
  assert.equal(probeOptionLabel(MAC, fresh, heard), `${MAC} · not heard yet`)
})

test('the plant a probe belongs to, for the Probes tab', () => {
  const plants = [{ id: 1, name: 'Agastache East' }, { id: 21, name: '' }]
  assert.equal(probePlantLabel({ plant_id: 1 }, plants), 'Agastache East')
  assert.equal(probePlantLabel({ plant_id: 21 }, plants), 'Plant 21')   // unnamed plant
  assert.equal(probePlantLabel({ plant_id: null }, plants), null)       // unassigned
  assert.equal(probePlantLabel({ plant_id: 7 }, plants), null)          // plant not in the list
})

test('how many plants the hub holds, and when it is full', () => {
  assert.deepEqual(plantCapLine(3, 16), { text: '3 of 16 plants', full: false })
  assert.deepEqual(plantCapLine(1, 16), { text: '1 of 16 plants', full: false })
  assert.deepEqual(plantCapLine(16, 16),
    { text: '16 of 16 plants. The hub is full: delete a plant to add another.', full: true })
})
