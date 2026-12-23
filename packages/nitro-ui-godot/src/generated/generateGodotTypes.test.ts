import { describe, expect, test } from 'bun:test'
import {
  type ApiClass,
  type ApiMethod,
  type ExtensionApi,
  generateGodotTypes,
  parseExtensionApi,
} from '../../scripts/generate-godot-types'

function method(name: string, options: Partial<ApiMethod> = {}): ApiMethod {
  return { name: name, is_static: false, is_vararg: false, is_virtual: false, ...options }
}

const node: ApiClass = {
  name: 'Node',
  inherits: 'Object',
  enums: [{ name: 'Mode', is_bitfield: false, values: [{ name: 'MODE_ON', value: 1 }] }],
  properties: [
    { name: 'process_mode', type: 'int', getter: 'get_process_mode', setter: 'set_process_mode' },
    { name: 'tree_depth', type: 'int', getter: 'get_tree_depth' },
    {
      name: 'texture',
      type: 'Texture2D,-AtlasTexture',
      getter: 'get_texture',
      setter: 'set_texture',
    },
  ],
  methods: [
    method('get_process_mode', { return_value: { type: 'enum::Node.Mode' } }),
    method('set_process_mode', { arguments: [{ name: 'mode', type: 'enum::Node.Mode' }] }),
    method('_process', { is_virtual: true, arguments: [{ name: 'delta', type: 'float' }] }),
    method('add_child', {
      arguments: [
        { name: 'node', type: 'Node' },
        { name: 'force_readable_name', type: 'bool', default_value: 'false' },
      ],
    }),
    method('get_children', { return_value: { type: 'typedarray::Node' } }),
    method('get_maps', { return_value: { type: 'typedarray::27/0:' } }),
    method('get_fonts', { return_value: { type: 'typedarray::24/17:Font' } }),
    method('find', {
      arguments: [{ name: 'in', type: 'StringName' }],
      return_value: { type: 'Variant' },
    }),
    method('rpc', { is_vararg: true, arguments: [{ name: 'method', type: 'StringName' }] }),
    method('read_pointer', { arguments: [{ name: 'data', type: 'const uint8_t*' }] }),
    method('print_orphans', { is_static: true }),
  ],
  signals: [
    { name: 'child_entered', arguments: [{ name: 'node', type: 'Node' }] },
    { name: 'ready' },
  ],
}

const api: ExtensionApi = {
  header: { version_major: 4, version_minor: 8, version_patch: 0, version_status: 'stable' },
  global_enums: [
    { name: 'Variant.Type', is_bitfield: false, values: [{ name: 'TYPE_NIL', value: 0 }] },
    { name: 'KeyModifierMask', is_bitfield: true, values: [{ name: 'KEY_MASK_ALT', value: 2 }] },
  ],
  classes: [
    {
      name: 'Object',
      methods: [
        method('call', { is_vararg: true }),
        method('get_class', { return_value: { type: 'String' } }),
      ],
    },
    { name: 'Resource', inherits: 'Object' },
    { name: 'Font', inherits: 'Resource' },
    { name: 'Texture2D', inherits: 'Resource' },
    node,
    { name: 'Node2D', inherits: 'Node', signals: [{ name: 'moved' }] },
    { name: 'Input', inherits: 'Object' },
  ],
  singletons: [{ name: 'Input', type: 'Input' }],
}

describe('generateGodotTypes', () => {
  const code = generateGodotTypes(api, ['Node2D', 'Resource'])

  test('includes base classes and nothing else', () => {
    expect(code).toContain('export interface Object extends GodotNodeProxy {')
    expect(code).toContain('export interface Node extends Object {')
    expect(code).not.toContain('interface Font')
    expect(code).toContain('export interface GodotSingletons {}')
    expect(generateGodotTypes(api, ['Input'])).toContain(
      'export interface GodotSingletons {\n  Input: Input\n}',
    )
  })

  test('makes a class without members an alias of its base class', () => {
    expect(generateGodotTypes(api, ['Font'])).toContain('export type Font = Resource')
  })

  test('generates properties in place of their accessors', () => {
    expect(code).toContain('  processMode: NodeMode\n')
    expect(code).toContain('  readonly treeDepth: number\n')
    expect(code).not.toContain('getProcessMode')
    expect(code).not.toContain('setProcessMode')
  })

  test('uses the closest included base class', () => {
    expect(code).toContain('  texture: Resource | null\n')
    expect(code).toContain('  getFonts(): Resource[]\n')
  })

  test('generates methods', () => {
    expect(code).toContain('  addChild(node: Node | null, forceReadableName?: boolean): void\n')
    expect(code).toContain('  getChildren(): Node[]\n')
    expect(code).toContain('  getMaps(): (GodotOutputDictionary | Values.GodotEntryDictionary)[]\n')
    expect(code).toContain('  find(in_: string | Values.GodotName): GodotOutput\n')
    expect(code).toContain(
      '  rpc(method: string | Values.GodotName, ...args: GodotInput[]): void\n',
    )
    expect(code).toContain('export interface NodeStatics {\n  printOrphans(): void\n}')
  })

  test('leaves out members JavaScript cannot call or the proxy declares', () => {
    expect(code).not.toContain('_process(')
    expect(code).not.toContain('readPointer')
    expect(code).not.toMatch(/^ {2}call\(/m)
  })

  test('generates signals that extend the inherited ones', () => {
    expect(code).toContain(
      'export interface NodeSignals {\n  childEntered: [node: Node]\n  ready: []\n}',
    )
    expect(code).toContain('export interface Node2DSignals extends NodeSignals {\n  moved: []\n}')
    expect(code).toContain('  readonly [godotSignals]?: Node2DSignals\n')
  })

  test('generates enums and flags', () => {
    expect(code).toContain('export const NodeMode = {\n  MODE_ON: 1,\n} as const')
    expect(code).toContain('export const VariantType = {')
    expect(code).toContain('export type KeyModifierMask = number')
  })

  test('rejects unknown classes', () => {
    expect(() => generateGodotTypes(api, ['Missing'])).toThrow('Godot has no class "Missing".')
  })
})

describe('parseExtensionApi', () => {
  test('accepts an API description', () => {
    expect(parseExtensionApi(JSON.stringify(api))).toEqual(api)
  })
  test.each([
    '{}',
    '[]',
    'null',
    '{"header":{"version_major":4,"version_minor":8},"classes":[{}]}',
  ])('rejects %s', (json) => {
    expect(() => parseExtensionApi(json)).toThrow('not a Godot extension_api.json')
  })
})
