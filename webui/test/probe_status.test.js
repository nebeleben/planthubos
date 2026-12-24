// What the dashboard says about a plant's probe (src/probe_status.js).
import { test } from 'node:test'
import assert from 'node:assert/strict'
import { probeStatus } from '../src/probe_status.js'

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
