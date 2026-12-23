import { describe, expect, test } from 'bun:test'
import { getGodotNameCandidates, toCamelCase } from './memberNames'

describe('member names', () => {
  test.each([
    ['position', 'position'],
    ['add_child', 'addChild'],
    ['get_world_2d', 'getWorld2d'],
    ['generic_6dof_joint_set_param', 'generic6dofJointSetParam'],
    ['store_8', 'store8'],
    ['_private_name', '_privateName'],
    ['didChange', 'didChange'],
  ])('%s becomes %s and can be found again', (godotName, camelCase) => {
    expect(toCamelCase(godotName)).toBe(camelCase)
    expect(getGodotNameCandidates(camelCase)).toContain(godotName)
  })

  test('keeps Godot names unchanged', () => {
    expect(getGodotNameCandidates('body_entered')[0]).toBe('body_entered')
  })
})
