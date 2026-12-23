internal import Foundation
internal import NitroModules

/// Resolves the paths that JavaScript passes to the engine. Follows `resolvePath` of the engine core.
enum GodotPaths {
  private static let bundleScheme = "bundle://"

  /// Returns the filesystem path of a `bundle://` path or `file://` URL, and other paths unchanged.
  /// - Throws: If a `bundle://` path is empty or leaves the bundle.
  static func resolve(_ path: String, in bundle: Bundle = .main) throws -> String {
    if path.hasPrefix(bundleScheme) {
      let components = path.dropFirst(bundleScheme.count).split(separator: "/").filter { $0 != "." }
      guard !components.isEmpty, !components.contains("..") else {
        throw RuntimeError("\"\(path)\" does not name a file or directory in the app's bundle.")
      }
      guard let resources = bundle.resourceURL else {
        throw RuntimeError("The app has no resource directory.")
      }
      return resources.appendingPathComponent(components.joined(separator: "/")).path
    }
    if path.hasPrefix("file://"), let url = URL(string: path) {
      return url.path
    }
    return path
  }
}
