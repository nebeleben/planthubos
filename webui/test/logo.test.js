// The header logo (LogoMark in src/app.jsx): green gradient by day, at night a
// plain fill in the colour of the "PlantHub" title next to it.
import { test } from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = (p) => readFileSync(new URL(`../${p}`, import.meta.url), 'utf8')

test('day gradient uses fixed colours, no CSS variables in the stops', () => {
  // WebKit can paint gradient stops taken from CSS variables black
  const app = read('src/app.jsx')
  assert.doesNotMatch(app, /stop-color:\s*var\(/)
  // the SVG attribute itself: Preact (unlike React) doesn't turn stopColor
  // into stop-color, and a stop without a colour paints black
  assert.match(app, /stop-color="#8fd16f"/)
  assert.match(app, /stop-color="#2f7a43"/)
  assert.doesNotMatch(app, /stopColor/)
})

test('at night the logo takes the title colour, by toggle and by system setting', () => {
  const css = read('src/style.css')
  assert.match(css, /:root\[data-theme='dark'\] \.app \.brand-mark \* \{ fill: currentColor; \}/)
  assert.match(css, /:root:not\(\[data-theme='light'\]\) \.app \.brand-mark \* \{ fill: currentColor; \}/)
  // the title has no colour of its own: it and the logo inherit the same one
  const h1 = css.match(/\.app h1 \{[^}]*\}/)[0]
  assert.doesNotMatch(h1, /(^|[^-])color:/)
  assert.doesNotMatch(css, /--logo-[ab]/)
})
