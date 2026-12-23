/**
 * Generates `src/generated/godot-api.ts` from Godot's `extension_api.json`.
 *
 *   bun scripts/generate-godot-types.ts                    Types for the core classes
 *   bun scripts/generate-godot-types.ts --all              Types for every class
 *   bun scripts/generate-godot-types.ts --classes Path2D   Types for the core classes and these, comma separated
 *   bun scripts/generate-godot-types.ts --check            Fail if the output is out of date
 *
 * `--input <path>` selects the JSON. It defaults to `vendor/headers/extension_api.json` if that exists, and to a
 * pinned download of the official Godot 4.8 file otherwise. `--output <path>` selects the generated file.
 */
import { existsSync } from 'node:fs'
import { join, relative } from 'node:path'
import { parseArgs } from 'node:util'
import { toCamelCase } from '../src/api/memberNames'

const packageDirectory = join(import.meta.dir, '..')
const vendoredInput = join(packageDirectory, 'vendor/headers/extension_api.json')
const defaultOutput = join(packageDirectory, 'src/generated/godot-api.ts')
const pinnedInput = {
  url: 'https://raw.githubusercontent.com/godotengine/godot-cpp/7d69bf214ce5f4bd2a75ce9047f606bdd536e679/gdextension/extension_api-4-8.json',
  sha256: 'c0be5e2f1eaf3243e32acaf7bce04c591bcae6a6cab1246c446db9c6e3e81af5',
}

/** The classes in the committed types. Their base classes are always included. */
export const coreClasses = [
  'Object',
  'RefCounted',
  'Resource',
  'PackedScene',
  'Node',
  'Node2D',
  'Node3D',
  'CanvasItem',
  'CanvasLayer',
  'Control',
  'Viewport',
  'SubViewport',
  'Window',
  'SceneTree',
  'SceneTreeTimer',
  'MainLoop',
  'Engine',
  'Input',
  'InputMap',
  'OS',
  'Time',
  'Performance',
  'DisplayServer',
  'ClassDB',
  'ProjectSettings',
  'AudioServer',
  'PhysicsServer2D',
  'PhysicsServer3D',
  'RenderingServer',
  'TranslationServer',
  'ResourceLoader',
  'ResourceSaver',
  'DirAccess',
  'FileAccess',
  'ConfigFile',
  'JSON',
  'Area2D',
  'Area3D',
  'CharacterBody2D',
  'CharacterBody3D',
  'RigidBody2D',
  'RigidBody3D',
  'StaticBody2D',
  'StaticBody3D',
  'CollisionShape2D',
  'CollisionShape3D',
  'RayCast2D',
  'RayCast3D',
  'KinematicCollision2D',
  'KinematicCollision3D',
  'World2D',
  'World3D',
  'Shape2D',
  'Shape3D',
  'Camera2D',
  'Camera3D',
  'Sprite2D',
  'Sprite3D',
  'AnimatedSprite2D',
  'MeshInstance3D',
  'Light3D',
  'DirectionalLight3D',
  'WorldEnvironment',
  'Environment',
  'GPUParticles2D',
  'GPUParticles3D',
  'TileMapLayer',
  'Animation',
  'AnimationPlayer',
  'AnimationTree',
  'AudioStream',
  'AudioStreamPlayer',
  'AudioStreamPlayer2D',
  'AudioStreamPlayer3D',
  'Timer',
  'Tween',
  'PropertyTweener',
  'CallbackTweener',
  'MethodTweener',
  'IntervalTweener',
  'Texture2D',
  'ImageTexture',
  'Image',
  'Material',
  'ShaderMaterial',
  'StandardMaterial3D',
  'Shader',
  'Mesh',
  'Script',
  'Font',
  'Theme',
  'Label',
  'Button',
  'TextureRect',
  'ColorRect',
  'ProgressBar',
  'LineEdit',
  'InputEvent',
  'InputEventAction',
  'InputEventKey',
  'InputEventScreenTouch',
  'InputEventScreenDrag',
]

/** Members {@linkcode GodotNodeProxy} declares itself. */
const proxyMembers = new Set([
  'raw',
  'call',
  'get',
  'set',
  'on',
  'once',
  'disconnectAll',
  'free',
  'toString',
])

/** `Variant.Type` in order, for the element types `typedarray` spells as numbers. */
const variantTypes = [
  'Variant',
  'bool',
  'int',
  'float',
  'String',
  'Vector2',
  'Vector2i',
  'Rect2',
  'Rect2i',
  'Vector3',
  'Vector3i',
  'Transform2D',
  'Vector4',
  'Vector4i',
  'Plane',
  'Quaternion',
  'AABB',
  'Basis',
  'Transform3D',
  'Projection',
  'Color',
  'StringName',
  'NodePath',
  'RID',
  'Object',
  'Callable',
  'Signal',
  'Dictionary',
  'Array',
  'PackedByteArray',
  'PackedInt32Array',
  'PackedInt64Array',
  'PackedFloat32Array',
  'PackedFloat64Array',
  'PackedStringArray',
  'PackedVector2Array',
  'PackedVector3Array',
  'PackedColorArray',
  'PackedVector4Array',
]

const reservedWords = new Set([
  'arguments',
  'await',
  'break',
  'case',
  'catch',
  'class',
  'const',
  'continue',
  'debugger',
  'default',
  'delete',
  'do',
  'else',
  'enum',
  'eval',
  'export',
  'extends',
  'false',
  'finally',
  'for',
  'function',
  'if',
  'implements',
  'import',
  'in',
  'instanceof',
  'interface',
  'let',
  'new',
  'null',
  'package',
  'private',
  'protected',
  'public',
  'return',
  'static',
  'super',
  'switch',
  'this',
  'throw',
  'true',
  'try',
  'typeof',
  'var',
  'void',
  'while',
  'with',
  'yield',
])

export interface ApiArgument {
  name: string
  type: string
  default_value?: string
}

export interface ApiMethod {
  name: string
  is_static: boolean
  is_vararg: boolean
  is_virtual: boolean
  return_value?: { type: string }
  arguments?: ApiArgument[]
}

export interface ApiProperty {
  name: string
  type: string
  getter?: string
  setter?: string
}

export interface ApiEnum {
  name: string
  is_bitfield: boolean
  values: { name: string; value: number }[]
}

export interface ApiClass {
  name: string
  inherits?: string
  enums?: ApiEnum[]
  methods?: ApiMethod[]
  properties?: ApiProperty[]
  signals?: { name: string; arguments?: ApiArgument[] }[]
}

export interface ExtensionApi {
  header: {
    version_major: number
    version_minor: number
    version_patch: number
    version_status: string
  }
  global_enums: ApiEnum[]
  classes: ApiClass[]
  singletons: { name: string; type: string }[]
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === 'object' && value !== null
}

function isNamedList(value: unknown): boolean {
  return (
    Array.isArray(value) && value.every((item) => isRecord(item) && typeof item.name === 'string')
  )
}

function isExtensionApi(value: unknown): value is ExtensionApi {
  if (!isRecord(value) || !isRecord(value.header)) return false
  const { version_major: major, version_minor: minor } = value.header
  if (typeof major !== 'number' || typeof minor !== 'number') return false
  if (
    !isNamedList(value.global_enums) ||
    !isNamedList(value.singletons) ||
    !Array.isArray(value.classes)
  )
    return false
  return value.classes.every(
    (item) =>
      isRecord(item) &&
      typeof item.name === 'string' &&
      [item.enums, item.methods, item.properties, item.signals].every(
        (list) => list === undefined || isNamedList(list),
      ),
  )
}

/** Parses the contents of an `extension_api.json`. */
export function parseExtensionApi(json: string): ExtensionApi {
  const value: unknown = JSON.parse(json)
  if (!isExtensionApi(value)) throw new Error('This is not a Godot extension_api.json.')
  return value
}

type Position = 'input' | 'output'

/** Generates the TypeScript source for some classes and their base classes. */
export function generateGodotTypes(api: ExtensionApi, classNames: Iterable<string>): string {
  const classes = new Map(api.classes.map((item) => [item.name, item]))
  const included = new Set<string>()
  for (const name of classNames) {
    if (!classes.has(name)) throw new Error(`Godot has no class "${name}".`)
    let current: string | undefined = name
    while (current !== undefined && !included.has(current)) {
      included.add(current)
      current = classes.get(current)?.inherits
    }
  }
  const includedClasses = api.classes.filter((item) => included.has(item.name))

  const enumNames = new Map<string, string>()
  const enums: string[] = []
  function addEnum(item: ApiEnum, scope: string) {
    const name = (scope + item.name).replaceAll('.', '')
    enumNames.set(scope === '' ? item.name : `${scope}.${item.name}`, name)
    enums.push(renderEnum(name, item))
  }
  for (const item of api.global_enums) addEnum(item, '')
  for (const item of includedClasses)
    for (const member of item.enums ?? []) addEnum(member, item.name)

  /** The class itself, or its closest included base class. */
  function resolveClass(name: string): string | undefined {
    let current: string | undefined = name
    while (current !== undefined && !included.has(current)) current = classes.get(current)?.inherits
    return current
  }

  function resolveType(type: string, position: Position): string | undefined {
    if (type.includes('*')) return undefined
    const [kind, parameter] = type.split(/::(.*)/s)
    switch (kind) {
      case 'enum':
      case 'bitfield':
        return enumNames.get(parameter ?? '') ?? 'number'
      case 'typedarray': {
        // Hinted elements are spelled `<Variant.Type>/<PropertyHint>:<class>`.
        const hinted = /^(\d+)\/\d+:(.*)$/.exec(parameter ?? '')
        const element = hinted === null ? parameter : hinted[2] || variantTypes[Number(hinted[1])]
        const elementType = resolveType(element ?? 'Variant', position)?.replace(/ \| null$/, '')
        if (elementType === undefined) return undefined
        return elementType.includes(' ') ? `(${elementType})[]` : `${elementType}[]`
      }
      case 'typeddictionary':
        return resolveType('Dictionary', position)
    }
    const builtin = resolveBuiltin(type, position)
    if (builtin !== undefined) return builtin
    // Resource hints list the accepted classes, and the excluded ones with a minus sign.
    const accepted = type.split(',').filter((name) => !name.startsWith('-'))
    const resolved = new Set(accepted.map(resolveClass))
    if (resolved.has(undefined)) return undefined
    return `${[...resolved].join(' | ')} | null`
  }

  /** Properties declare enums as `int`. Only their getters name the enum. */
  function resolvePropertyType(owner: ApiClass, property: ApiProperty): string {
    if (property.type !== 'int') return property.type
    let current: ApiClass | undefined = owner
    while (current !== undefined) {
      const getter = current.methods?.find((method) => method.name === property.getter)
      if (getter !== undefined) return getter.return_value?.type ?? property.type
      current = current.inherits === undefined ? undefined : classes.get(current.inherits)
    }
    return property.type
  }

  function renderMethod(method: ApiMethod): string | undefined {
    const parameters: string[] = []
    for (const argument of method.arguments ?? []) {
      const type = resolveType(argument.type, 'input')
      if (type === undefined) return undefined
      const optional = argument.default_value === undefined ? '' : '?'
      parameters.push(`${renderParameterName(argument.name)}${optional}: ${type}`)
    }
    if (method.is_vararg) parameters.push('...args: GodotInput[]')
    const returnType =
      method.return_value === undefined ? 'void' : resolveType(method.return_value.type, 'output')
    if (returnType === undefined) return undefined
    return `  ${renderKey(toCamelCase(method.name))}(${parameters.join(', ')}): ${returnType}`
  }

  function renderClass(item: ApiClass): string {
    const parts: string[] = []
    const members: string[] = []
    const signals = item.signals ?? []
    if (signals.length > 0) {
      const lines = signals.map((signal) => {
        const args = (signal.arguments ?? []).map((argument) => {
          const type =
            resolveType(argument.type, 'output')?.replace(/ \| null$/, '') ?? 'GodotOutput'
          return `${renderParameterName(argument.name)}: ${type}`
        })
        return `  ${renderKey(toCamelCase(signal.name))}: [${args.join(', ')}]`
      })
      const base = findSignalsBase(item)
      const heritage = base === undefined ? '' : ` extends ${base}Signals`
      parts.push(`export interface ${item.name}Signals${heritage} {\n${lines.join('\n')}\n}`)
      members.push(`  readonly [godotSignals]?: ${item.name}Signals`)
    }
    const accessors = new Set<string>()
    for (const property of item.properties ?? []) {
      const type = resolveType(resolvePropertyType(item, property), 'output')
      if (type === undefined) continue
      const modifier = property.setter === undefined || property.setter === '' ? 'readonly ' : ''
      members.push(`  ${modifier}${renderKey(toCamelCase(property.name))}: ${type}`)
      for (const accessor of [property.getter, property.setter])
        if (accessor !== undefined) accessors.add(accessor)
    }
    for (const method of item.methods ?? []) {
      if (method.is_virtual || method.is_static || proxyMembers.has(toCamelCase(method.name)))
        continue
      // Indexed accessors such as `get_param(param)` also exist as ordinary methods.
      const isSetter = method.return_value === undefined
      const isAccessor =
        accessors.has(method.name) && (method.arguments ?? []).length === (isSetter ? 1 : 0)
      if (isAccessor) continue
      const line = renderMethod(method)
      if (line !== undefined) members.push(line)
    }
    const base = item.inherits ?? 'GodotNodeProxy'
    parts.push(
      members.length === 0
        ? `export type ${item.name} = ${base}`
        : `export interface ${item.name} extends ${base} {\n${members.join('\n')}\n}`,
    )
    const statics = renderStatics(item)
    if (statics.length > 0)
      parts.push(`export interface ${item.name}Statics {\n${statics.join('\n')}\n}`)
    return parts.join('\n\n')
  }

  function renderStatics(item: ApiClass): string[] {
    const methods = (item.methods ?? []).filter((method) => method.is_static && !method.is_virtual)
    return methods.map(renderMethod).filter((line) => line !== undefined)
  }

  function findSignalsBase(item: ApiClass): string | undefined {
    let current = item.inherits
    while (current !== undefined) {
      const base = classes.get(current)
      if ((base?.signals ?? []).length > 0) return current
      current = base?.inherits
    }
    return undefined
  }

  const singletons = api.singletons.filter((item) => included.has(item.type))
  const statics = includedClasses.filter((item) => renderStatics(item).length > 0)
  const { header } = api
  const version = `${header.version_major}.${header.version_minor}.${header.version_patch}-${header.version_status}`
  const sections = [
    `
// Generated by scripts/generate-godot-types.ts from the Godot ${version} API. Do not edit.
import type { GodotInput, GodotInputDictionary } from '../api/GodotInput'
import type { GodotNodeProxy, godotSignals } from '../api/GodotNodeProxy'
import type { GodotOutput, GodotOutputDictionary } from '../api/GodotOutput'
import type * as Values from '../types/GodotValue'
`.trim(),
    ...enums,
    ...includedClasses.map(renderClass),
    `/** Classes by their Godot name. */\n${renderMap(
      'GodotClasses',
      includedClasses.map((item) => [item.name, item.name]),
    )}`,
    `/** Singletons by their Godot name. */\n${renderMap(
      'GodotSingletons',
      singletons.map((item) => [item.name, item.type]),
    )}`,
    `/** Static methods by the Godot name of their class. */\n${renderMap(
      'GodotStatics',
      statics.map((item) => [item.name, `${item.name}Statics`]),
    )}`,
  ]
  return `${sections.join('\n\n')}\n`
}

function resolveBuiltin(type: string, position: Position): string | undefined {
  const isInput = position === 'input'
  switch (type) {
    case 'bool':
      return 'boolean'
    case 'int':
      return isInput ? 'number | bigint' : 'number'
    case 'float':
      return 'number'
    case 'String':
      return 'string'
    case 'StringName':
    case 'NodePath':
      return isInput ? 'string | Values.GodotName' : 'string'
    case 'Variant':
      return isInput ? 'GodotInput' : 'GodotOutput'
    case 'Array':
      return isInput ? 'readonly GodotInput[]' : 'GodotOutput[]'
    case 'Dictionary':
      return `${isInput ? 'GodotInputDictionary' : 'GodotOutputDictionary'} | Values.GodotEntryDictionary`
    case 'PackedByteArray':
      return 'ArrayBuffer'
    case 'PackedStringArray':
      return isInput
        ? 'readonly string[] | Values.GodotPackedStringArray'
        : 'Values.GodotPackedStringArray'
    case 'Vector2i':
    case 'Vector3i':
    case 'Vector4i':
    case 'Rect2i':
      return `Values.Godot${type.slice(0, -1)}`
    case 'Vector2':
    case 'Vector3':
    case 'Vector4':
    case 'Rect2':
    case 'Color':
    case 'Plane':
    case 'Quaternion':
    case 'AABB':
    case 'Basis':
    case 'Transform2D':
    case 'Transform3D':
    case 'Projection':
    case 'RID':
    case 'Callable':
    case 'Signal':
      return `Values.Godot${type}`
  }
  return /^Packed\w+Array$/.test(type) ? 'Values.GodotPackedArray' : undefined
}

function renderEnum(name: string, item: ApiEnum): string {
  const values = item.values.map((value) => `  ${value.name}: ${value.value},`)
  // Flags combine into values that are not listed.
  const type = item.is_bitfield ? 'number' : `(typeof ${name})[keyof typeof ${name}]`
  return `export const ${name} = {\n${values.join('\n')}\n} as const\nexport type ${name} = ${type}`
}

function renderMap(name: string, entries: [key: string, type: string][]): string {
  if (entries.length === 0) return `export interface ${name} {}`
  return `export interface ${name} {\n${entries.map(([key, type]) => `  ${renderKey(key)}: ${type}`).join('\n')}\n}`
}

function renderKey(name: string): string {
  return /^[A-Za-z_]\w*$/.test(name) ? name : `'${name}'`
}

function renderParameterName(name: string): string {
  const camelCase = toCamelCase(name).replace(/\W/g, '_')
  return reservedWords.has(camelCase) ? `${camelCase}_` : camelCase
}

/** Formats generated code the way `bun fmt` formats the repository. */
async function format(code: string, path: string): Promise<string> {
  const formatter = Bun.spawn([process.execPath, 'fmt', `--stdin-filepath=${path}`], {
    cwd: packageDirectory,
    stdin: new Blob([code]),
    stdout: 'pipe',
    stderr: 'inherit',
  })
  const formatted = await new Response(formatter.stdout).text()
  if ((await formatter.exited) !== 0) throw new Error('bun fmt failed.')
  return formatted
}

async function readInput(path: string | undefined): Promise<string> {
  if (path !== undefined) return Bun.file(path).text()
  if (existsSync(vendoredInput)) return Bun.file(vendoredInput).text()
  const response = await fetch(pinnedInput.url)
  if (!response.ok)
    throw new Error(`Downloading ${pinnedInput.url} failed with status ${response.status}.`)
  const json = await response.text()
  const sha256 = new Bun.CryptoHasher('sha256').update(json).digest('hex')
  if (sha256 !== pinnedInput.sha256)
    throw new Error(`${pinnedInput.url} has an unexpected SHA-256 of ${sha256}.`)
  return json
}

async function main() {
  const { values } = parseArgs({
    options: {
      input: { type: 'string' },
      output: { type: 'string', default: defaultOutput },
      classes: { type: 'string', default: '' },
      all: { type: 'boolean', default: false },
      check: { type: 'boolean', default: false },
    },
  })
  const api = parseExtensionApi(await readInput(values.input))
  let classNames: string[]
  if (values.all) {
    classNames = api.classes.map((item) => item.name)
  } else {
    classNames = [...coreClasses, ...values.classes.split(',').filter((name) => name !== '')]
  }
  const code = await format(generateGodotTypes(api, classNames), values.output)
  const outputName = relative(process.cwd(), values.output)
  if (!values.check) {
    await Bun.write(values.output, code)
    console.log(`Generated ${outputName}.`)
    return
  }
  const output = Bun.file(values.output)
  if ((await output.exists()) && (await output.text()) === code) {
    console.log(`${outputName} is up to date.`)
    return
  }
  console.error(`${outputName} is out of date. Run: bun scripts/generate-godot-types.ts`)
  process.exitCode = 1
}

if (import.meta.main) await main()
