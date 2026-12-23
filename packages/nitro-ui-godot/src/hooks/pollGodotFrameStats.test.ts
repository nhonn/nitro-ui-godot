import { expect, jest, mock, test } from 'bun:test'
import { createFakeInstance } from '../__fixtures__/fakeGodot'
import { pollGodotFrameStats } from './pollGodotFrameStats'

test('reports immediately, on every interval, and until the engine stops', () => {
  jest.useFakeTimers()
  try {
    const instance = createFakeInstance()
    const onStats = mock(() => {})
    const stop = pollGodotFrameStats(instance, 100, onStats)
    expect(onStats).toHaveBeenCalledTimes(1)
    jest.advanceTimersByTime(250)
    expect(onStats).toHaveBeenCalledTimes(3)
    instance.stop()
    jest.advanceTimersByTime(500)
    expect(onStats).toHaveBeenCalledTimes(3)
    expect(jest.getTimerCount()).toBe(0)
    stop()
  } finally {
    jest.useRealTimers()
  }
})

test('rejects an interval that is not positive', () => {
  expect(() => pollGodotFrameStats(createFakeInstance(), 0, () => {})).toThrow(RangeError)
})
