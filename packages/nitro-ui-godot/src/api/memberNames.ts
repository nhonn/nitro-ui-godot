/** Converts a Godot name such as `get_world_2d` to camelCase, such as `getWorld2d`. */
export function toCamelCase(name: string): string {
  return name.replace(/(?<=[A-Za-z0-9])_([A-Za-z0-9])/g, (_, character: string) =>
    character.toUpperCase(),
  )
}

/** Converts a camelCase name to snake_case without splitting digits, so `store8` stays `store8`. */
export function toSnakeCase(name: string): string {
  return name.replace(/(?<=.)[A-Z]/g, (character) => `_${character}`).toLowerCase()
}

/**
 * Returns the Godot names a camelCase name can stand for, most likely first.
 *
 * camelCase does not record underscores before digits, so `getWorld2d` can be `get_world2d` or `get_world_2d`.
 * A few Godot members are camelCase already. Together these cover every member of the Godot 4.8 API.
 */
export function getGodotNameCandidates(name: string): string[] {
  const snakeCase = toSnakeCase(name)
  const splitDigits = snakeCase.replace(/(?<=[a-z])(?=\d)/g, '_')
  return [...new Set([snakeCase, splitDigits, name])]
}
