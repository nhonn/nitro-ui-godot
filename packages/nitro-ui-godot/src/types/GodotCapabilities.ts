import type { GodotRenderer } from './GodotRenderer'

/** What the engine supports on this device, returned by {@linkcode GodotEngine.getPlatformCapabilities}. */
export interface GodotCapabilities {
  /** The values {@linkcode GodotEngineOptions.renderer} accepts. */
  availableRenderers: GodotRenderer[]
  /** Whether {@linkcode GodotInstance.createEmbeddedWindow} works, so several views can show different windows. */
  supportsEmbeddedWindows: boolean
  /** Whether {@linkcode GodotEngineOptions.transparentBackground} has an effect. */
  supportsTransparentBackground: boolean
  /** Whether {@linkcode GodotEngineOptions.enableThreading} has an effect. */
  supportsThreading: boolean
  /** Whether {@linkcode GodotEngine.start} works again in the same process after {@linkcode GodotEngine.stop}. */
  supportsRestart: boolean
}
