import { useEffect, useState } from 'preact/hooks'
import { authHeaders } from '../lib/auth.js'

export function NetworkTab() {
  const [networks, setNetworks] = useState(null)
  const [ssid, setSsid] = useState('')
  const [password, setPassword] = useState('')
  const [hostname, setHostname] = useState('planthub')   // until the hub says
  const [state, setState] = useState('idle') // idle | scanning | joining | sent | error | unauth

  async function scan() {
    setState('scanning')
    try {
      const res = await fetch('/api/v1/wifi/scan')
      const data = await res.json()
      setNetworks(data.networks)
      setState('idle')
    } catch {
      setState('error')
    }
  }

  useEffect(() => { scan() }, [])

  async function join(e) {
    e.preventDefault()
    setState('joining')
    try {
      // Before joining: the hub leaves this network the moment it switches.
      const status = await fetch('/api/v1/status').then((r) => r.json()).catch(() => ({}))
      setHostname(status.hostname ?? 'planthub')
      const res = await fetch('/api/v1/wifi', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json', ...authHeaders() },
        body: JSON.stringify({ ssid, password }),
      })
      if (res.ok) setState('sent')
      else setState(res.status === 401 ? 'unauth' : 'error')
    } catch {
      setState('error')
    }
  }

  if (state === 'sent') {
    return (
      <div class="panel">
        <h2>Joining "{ssid}"...</h2>
        <p>
          The hub is switching to your WiFi. Reconnect your device to that network,
          then try <code>http://{hostname}.lan</code> or
          {' '}<code>http://{hostname}.fritz.box</code>. If neither opens, look for
          {' '}<code>{hostname}</code> in your router's device list and use its IP.
          If the hub cannot join, the PlantHub access point reappears after
          ~30 seconds.
        </p>
      </div>
    )
  }

  return (
    <div class="panel">
      <h2>WiFi Setup</h2>
      <button onClick={scan} disabled={state === 'scanning'}>
        {state === 'scanning' ? 'Scanning…' : 'Rescan'}
      </button>
      <ul class="networks">
        {networks?.map((n) => (
          <li key={n.ssid}>
            <button onClick={() => setSsid(n.ssid)}>
              {n.ssid} {n.secure ? '🔒' : ''} ({n.rssi} dBm)
            </button>
          </li>
        ))}
      </ul>
      <form onSubmit={join}>
        <label>
          SSID
          <input value={ssid} onInput={(e) => setSsid(e.currentTarget.value)} required maxlength={32} />
        </label>
        <label>
          Password
          <input type="password" value={password} onInput={(e) => setPassword(e.currentTarget.value)} maxlength={64} />
        </label>
        <button type="submit" class="btn-primary" disabled={state === 'joining' || !ssid}>
          {state === 'joining' ? 'Sending…' : 'Join'}
        </button>
      </form>
      {state === 'unauth' && <p class="error">unauthorized — set the hub key in Config</p>}
      {state === 'error' && <p class="error">Request failed — is the hub reachable?</p>}
    </div>
  )
}
