import { describe, expect, test } from 'bun:test'
import {
  isBundledPath,
  isGodotPath,
  isPackFile,
  resolveBundledPath,
  resourcePath,
  userPath,
} from './paths'

describe('isPackFile', () => {
  test.each(['game.pck', '/data/game.PCK', 'bundle://dlc/extra.zip'])('accepts %s', (path) => {
    expect(isPackFile(path)).toBe(true)
  })
  test.each(['game', 'game.pck/', 'game.pck.txt', '.pck', 'dir/.zip', ''])(
    'rejects "%s"',
    (path) => {
      expect(isPackFile(path)).toBe(false)
    },
  )
})

describe('resolveBundledPath', () => {
  test.each([
    ['game.pck', 'bundle://game.pck'],
    ['./packs//dlc/../game.pck', 'bundle://packs/game.pck'],
    ['project/', 'bundle://project'],
    ['bundle://game.pck', 'bundle://game.pck'],
  ])('resolves %s to %s', (path, expected) => {
    expect(resolveBundledPath(path)).toBe(expected)
    expect(isBundledPath(expected)).toBe(true)
  })
  test.each([
    '',
    '.',
    '/game.pck',
    '../game.pck',
    'a/../../b',
    'file:///game.pck',
    'bundle://../x',
  ])('rejects "%s"', (path) => {
    expect(() => resolveBundledPath(path)).toThrow(TypeError)
  })
})

test('builds Godot paths', () => {
  expect(resourcePath('scenes/main.tscn')).toBe('res://scenes/main.tscn')
  expect(resourcePath('res://icon.svg')).toBe('res://icon.svg')
  expect(userPath('save.json')).toBe('user://save.json')
  expect(() => userPath('../save.json')).toThrow(TypeError)
  expect(isGodotPath('uid://abc')).toBe(true)
  expect(isGodotPath('bundle://game.pck')).toBe(false)
})
