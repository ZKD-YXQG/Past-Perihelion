// SPDX-License-Identifier: MIT
// Node 24, no DevEco installation or connected device required.
// Exercise the actual ArkTS state and polling methods. Device tests still
// cover window stacking, decoder callbacks, audio and gesture delivery.
import { readFileSync } from 'node:fs'
import { stripTypeScriptTypes } from 'node:module'
import { runInNewContext } from 'node:vm'
import assert from 'node:assert/strict'
const source = readFileSync(new URL('Native/ColdCinema.ets', import.meta.url), 'utf8')
const start = source.indexOf('export struct ColdCinema')
const end = source.indexOf('  build()')
assert(start > 0 && end > start)
const fields = source.slice(start, end)
  .replace('export struct ', 'class ')
  .replace(/@(State|Watch|StorageLink)(?:\('[a-zA-Z]+'\))? /g, '')
const captions = ['FlightLog', 'PrismFilm'].map(file => readFileSync(
  new URL('Native/' + file + '.ets', import.meta.url), 'utf8').replaceAll('export function ', 'function ')).join('\n')
const script = stripTypeScriptTypes(captions + '\n' + fields + '}\nnew ColdCinema()')
assert.ok(source.includes('Text(this.captionLine())'))
assert.ok(source.includes('.onClick(() => this.toggleCaptions())'))
const generation = 32768, ccBit = 16384
let cases = 0
for (const english of [0, 1]) for (let clip = 0; clip <= 6; clip++) {
  for (const event of [2, 3]) {
    let request = -1
    const responses = []
    const actions = []
    const plugin = {
      filmRequest() { return request },
      filmNotify(ticket, reply) { responses.push([ticket, reply]) }
    }
    class VideoController {
      stop() { actions.push('stop') }
      start() { actions.push('start') }
      pause() { actions.push('pause') }
    }
    const state = runInNewContext(script, { plugin, VideoController }, { timeout: 1000 })
    state.poll()
    state.ready = true
    for (let j = 0; j < 19; j++) state.poll()
    assert.equal(state.cover, -1, 'the engine has no frame yet')
    assert.equal(state.ticket, 0)
    request = 0
    state.poll()
    assert.equal(state.cover, 0)
    const ticket = generation + (clip > 0 ? 539 * 16 : 0) + 2 * clip + english
    request = ticket
    state.poll()
    assert.equal(state.ticket, ticket)
    assert.equal(state.captions, false)
    assert.equal(state.captionLine(), '')
    state.toggleCaptions()
    // Pick a real caption from the current revision without hardcoding its timing.
    for (state.elapsed = 0; state.elapsed < 103 && !state.captionLine(); state.elapsed += 0.125) {}
    const line = state.captionLine()
    assert.ok(line.length > 0)
    assert.equal(/[\u4e00-\u9fa5]/u.test(line), !english)
    const at = state.elapsed
    state.poll()
    assert.equal(state.captionLine(), line)
    assert.equal(state.elapsed, at)
    assert.deepEqual(actions, [])
    request = -ticket
    state.poll()
    assert.equal(state.ticket, ticket)
    assert.equal(state.cover, 0, 'a paused player must remain visible')
    assert.equal(actions.at(-1), 'pause')
    state.toggleCaptions()
    state.poll()
    assert.equal(state.elapsed, at)
    assert.equal(state.ticket, ticket)
    assert.equal(state.captionLine(), '')
    assert.deepEqual(actions, ['pause'])
    state.front = false
    request = ticket
    state.poll()
    assert.equal(actions.at(-1), 'pause')
    state.front = true
    state.visibilityChanged()
    assert.equal(actions.at(-1), 'start')
    if (event === 3) state.front = false
    state.finish(event)
    state.finish(3)
    const transfer = english ? -3 : -2
    // Simulate a cold game thread that has not consumed the callback.
    for (let k = 0; k < 44; ++k) {
      state.poll()
      assert.equal(state.cover, transfer)
    }
    state.toggleCaptions()
    assert.equal(state.captionLine(), '')
    assert.deepEqual(responses, [[ticket, 5], [ticket, 4], [ticket, event]])
    assert.equal(actions.filter(v => v === 'stop').length, 1)
    request = transfer
    state.poll()
    assert.equal(state.ticket, 0)
    assert.equal(state.cover, transfer)
    state.front = true
    state.visibilityChanged()
    request = 0
    state.poll()
    assert.equal(state.cover, 0)
    assert.equal(state.ticket, 0)
    request = ticket + generation + ccBit
    state.poll()
    assert.equal(state.ticket, request)
    assert.equal(state.captions, true, 'new clip honours the saved choice')
    assert.equal(Math.floor(request / 16) % 1024, clip ? 539 : 0, 'seek position unaffected')
    assert.equal(Math.floor(request / 2) % 8, clip, 'source unaffected')
    assert.equal(request % 2, english)
    assert.equal(state.reported, false)
    assert.equal(state.elapsed, 0)
    state.elapsed = at
    assert.equal(state.captionLine(), line)
    cases++
  }
}
console.log('KEPLER_HANDOFF_OK', cases, 'Chinese/English, helmet and six flight logs, captions, skip/end and decoder error')
