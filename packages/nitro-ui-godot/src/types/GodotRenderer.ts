/**
 * A rendering method or driver for {@linkcode GodotEngineOptions.renderer}.
 *
 * - `forward_plus`, `mobile`, `gl_compatibility`: a rendering method, with the platform's default driver.
 * - `vulkan`, `metal`, `opengl3`: a rendering driver, with the project's rendering method where the driver supports it.
 */
export type GodotRenderer =
  'gl_compatibility' | 'mobile' | 'forward_plus' | 'vulkan' | 'metal' | 'opengl3'
