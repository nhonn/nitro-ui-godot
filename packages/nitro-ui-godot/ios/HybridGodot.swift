internal import Foundation
internal import NitroModules

final class HybridGodot: HybridGodotSpec {
  static func add(a: Double, b: Double) throws -> Double {
    return a + b
  }

  static func greet(name: String) throws -> any Promise<String> {
    return .async {
      "Hi, \(name)!"
    }
  }
}
