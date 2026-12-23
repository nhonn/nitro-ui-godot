/** The version of the embedded engine, returned by {@linkcode GodotEngine.getVersion}. */
export interface GodotVersionInfo {
  major: number
  minor: number
  patch: number
  /** The release status, such as `stable` or `rc1`. */
  status: string
  /** The build name, such as `official` or `custom_build`. */
  build: string
  /** The commit hash the engine was built from. Empty if unknown. */
  hash: string
  /** The full version for display, such as `4.6-stable (official)`. */
  displayName: string
}
