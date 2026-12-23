import { Godot } from 'nitro-ui-godot'
import { describe, expect, it } from 'nitro-ui-harness'

// Runs inside the example app against the native module. Name platform-only files `*.ios.harness.ts` or `*.android.harness.ts`.
describe('Godot', () => {
  it('adds synchronously', () => {
    expect(Godot.add(2, 3)).toBe(5)
  })

  it('greets asynchronously', async () => {
    expect(await Godot.greet('Ada')).toBe('Hi, Ada!')
  })
})
