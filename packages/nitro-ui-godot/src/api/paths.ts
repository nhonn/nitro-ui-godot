const bundleScheme = 'bundle://'

/** Whether a path names a Godot pack: a `.pck` or `.zip` file. */
export function isPackFile(path: string): boolean {
  return /[^/]\.(pck|zip)$/i.test(path)
}

/** Whether a path names a file in the app's bundle, as returned by {@linkcode resolveBundledPath}. */
export function isBundledPath(path: string): boolean {
  return path.startsWith(bundleScheme)
}

/** Whether Godot resolves a path itself: a `res://`, `user://` or `uid://` path. */
export function isGodotPath(path: string): boolean {
  return /^(res|user|uid):\/\//.test(path)
}

/**
 * Returns the `bundle://` path of a file or directory shipped with the app: a bundle resource on iOS, or an
 * asset on Android. {@linkcode GodotEngineOptions.projectPath}, {@linkcode GodotEngineOptions.mainPack} and
 * {@linkcode GodotInstance.loadPack} accept it.
 * @param path The path relative to the bundle's resources or the `assets` directory.
 * @throws If the path is empty, absolute, or leaves the bundle.
 * @example
 * ```ts
 * GodotEngine.start({ projectPath: resolveBundledPath('game.pck') })
 * ```
 */
export function resolveBundledPath(path: string): string {
  if (isBundledPath(path))
    return bundleScheme + normalizeRelativePath(path.slice(bundleScheme.length))
  return bundleScheme + normalizeRelativePath(path)
}

/** Returns the `res://` path of a project file, such as `res://scenes/main.tscn`. */
export function resourcePath(path: string): string {
  return `res://${normalizeRelativePath(path.replace(/^res:\/\//, ''))}`
}

/** Returns the `user://` path of a file in the project's writable directory, such as `user://save.json`. */
export function userPath(path: string): string {
  return `user://${normalizeRelativePath(path.replace(/^user:\/\//, ''))}`
}

function normalizeRelativePath(path: string): string {
  if (path.startsWith('/') || /^[A-Za-z][\w+.-]*:/.test(path)) {
    throw new TypeError(`Expected a relative path, but got "${path}".`)
  }
  const segments: string[] = []
  for (const segment of path.split('/')) {
    if (segment === '' || segment === '.') continue
    if (segment === '..') {
      if (segments.pop() === undefined) throw new TypeError(`"${path}" leaves its root directory.`)
    } else {
      segments.push(segment)
    }
  }
  if (segments.length === 0)
    throw new TypeError('Expected a path to a file or directory, but got an empty path.')
  return segments.join('/')
}
