// swift-tools-version: 6.4

import Foundation
import PackageDescription

let name = "NitroUiGodot"
let generated = "nitrogen/generated"
let nitroDependencies: [Target.Dependency] = [
  .product(name: "NitroModules", package: "nitro-core"),
  .product(name: "NitroLayout", package: "nitro-ui-layout"),
  .product(name: "NitroUIRenderer", package: "nitro-ui-renderer"),
]
let cxxSettings: [CXXSetting] = [
  .define("DEBUG", .when(configuration: .debug)),
  .define("NDEBUG", .when(configuration: .release)),
  .disableWarning("nullability-extension"),
]
let swiftSources = ["ios", "\(generated)/apple/swift"]
let bridgeSources = ["c++", "NitroUiGodot-Swift-Cxx-Bridge.cpp", "NitroUiGodotAutolinking.cpp"]
// Handwritten C++ in cpp/ is shared with Android and compiles with the generated shared C++.
let cxxSources = ["\(generated)/shared/c++", "cpp"]
// The generated headers include handwritten ones as <NitroUiGodot/...>, so every target needs cpp/include.
let headerDirectories = ["cpp", "cpp/include"] + ["vendor/headers"].filter(exists)

// NitroUI integration. Nitrogen generates the bindings; this manifest owns the targets.
// The NitroUI CLI evaluates it from `.nitro/native/app-nitrouigodot`, next to `../nitro-core`. It links this package's
// directories there, but not its files.
let package = Package(
  name: name,
  platforms: [.iOS(.v16)],
  products: [
    .library(name: name, targets: ["\(name)Cxx", name, "\(name)SwiftBridge"])
  ],
  dependencies: [
    .package(path: "../nitro-core"),
    .package(path: "../nitro-ui-layout"),
    .package(path: "../nitro-ui-renderer"),
  ],
  targets: [
    libGodot(),
    .target(
      name: "\(name)Cxx",
      dependencies: ["LibGodot"] + nitroDependencies,
      path: ".",
      // The headers in cpp/include are only searched. Its module map is for Swift.
      exclude: excludes(in: ".", keeping: cxxSources) + ["cpp/include"],
      sources: cxxSources,
      publicHeadersPath: "\(generated)/shared/c++/include",
      cxxSettings: cxxSettings + headerSearchPaths(relativeTo: ".") + [
        .define("NITRO_UI_GODOT_HAS_LIBGODOT", to: "1")
      ],
      // LibGodot is a static library. It links the other frameworks it uses by itself.
      linkerSettings: [
        .linkedFramework("GameController"),
        .linkedFramework("Metal"),
        .linkedFramework("OpenGLES"),
        .linkedFramework("QuartzCore"),
        .linkedLibrary("c++"),
      ]
    ),
    .target(
      name: "\(name)AppleCxx",
      dependencies: [.target(name: "\(name)Cxx")] + nitroDependencies,
      path: "\(generated)/apple/\(name)AppleCxx",
      cxxSettings: cxxSettings + headerSearchPaths(relativeTo: "\(generated)/apple/\(name)AppleCxx")
    ),
    .target(
      name: name,
      dependencies: [.target(name: "\(name)Cxx"), .target(name: "\(name)AppleCxx")] + nitroDependencies,
      path: ".",
      exclude: excludes(in: ".", keeping: swiftSources),
      sources: swiftSources,
      cxxSettings: cxxSettings,
      swiftSettings: [
        // UIKit implementations run synchronously on the host's main thread.
        .swiftLanguageMode(.v5),
        .unsafeFlags(["-strict-concurrency=minimal"]),
        .enableUpcomingFeature("InternalImportsByDefault"),
        .enableUpcomingFeature("MemberImportVisibility"),
        .interoperabilityMode(.Cxx),
        .unsafeFlags(["-Xfrontend", "-clang-header-expose-decls=has-expose-attr-or-stdlib"]),
        .unsafeFlags([
          "-Xfrontend", "-clang-header-expose-module",
          "-Xfrontend", "NitroModules=NitroModules-Swift.h",
        ]),
        // Has the module map of `NitroUiGodotCore`, the C API of the engine core.
        .unsafeFlags(["-Xcc", "-I\(Context.packageDirectory)/cpp/include"]),
      ]
    ),
    .target(
      name: "\(name)SwiftBridge",
      dependencies: [.target(name: name), .target(name: "\(name)AppleCxx")] + nitroDependencies,
      path: "\(generated)/apple",
      exclude: excludes(in: "\(generated)/apple", keeping: bridgeSources) + ["c++/include"],
      sources: bridgeSources,
      publicHeadersPath: "c++/include",
      cxxSettings: cxxSettings + headerSearchPaths(relativeTo: "\(generated)/apple") + [
        .unsafeFlags(["-I${GENERATED_MODULEMAP_DIR}", "-fno-modules"])
      ]
    ),
  ],
  cxxLanguageStandard: .cxx20
)

/// The local engine build in vendor/ if there is one, and the release pinned in godot.json otherwise.
func libGodot() -> Target {
  let localPath = "vendor/ios/LibGodot.xcframework"
  if exists(localPath) {
    return .binaryTarget(name: "LibGodot", path: localPath)
  }

  struct Manifest: Decodable {
    struct Asset: Decodable {
      let url: String
      /// Null until the release is published.
      let sha256: String?
    }
    struct Assets: Decodable {
      let ios: [String: Asset]
    }
    let release: String
    let configuration: String
    let assets: Assets
  }

  // The NitroUI CLI does not link godot.json, but ios/ is a link into the directory that has it.
  let manifestURL = URL(fileURLWithPath: Context.packageDirectory)
    .appendingPathComponent("ios")
    .resolvingSymlinksInPath()
    .deletingLastPathComponent()
    .appendingPathComponent("godot.json")
  let manifest: Manifest
  do {
    manifest = try JSONDecoder().decode(Manifest.self, from: Data(contentsOf: manifestURL))
  } catch {
    fatalError("Cannot read \(manifestURL.path): \(error)")
  }
  guard let asset = manifest.assets.ios[manifest.configuration] else {
    fatalError("godot.json has no iOS asset for the \(manifest.configuration) configuration.")
  }
  guard let checksum = asset.sha256 else {
    fatalError(
      "The Godot engine release \(manifest.release) is not published yet: godot.json has no checksum for it. "
        + "Build the engine with godot/scripts and run godot/scripts/package.sh --local.")
  }
  return .binaryTarget(name: "LibGodot", url: asset.url, checksum: checksum)
}

func headerSearchPaths(relativeTo targetPath: String) -> [CXXSetting] {
  let depth = targetPath == "." ? 0 : targetPath.split(separator: "/").count
  let prefix = String(repeating: "../", count: depth)
  return headerDirectories.map { .headerSearchPath(prefix + $0) }
}

func exists(_ path: String) -> Bool {
  FileManager.default.fileExists(
    atPath: URL(fileURLWithPath: Context.packageDirectory).appendingPathComponent(path).path
  )
}

func excludes(in path: String, keeping sources: [String]) -> [String] {
  var parents: Set<String> = [""]
  for source in sources {
    var components = source.split(separator: "/").dropLast()
    while !components.isEmpty {
      parents.insert(components.joined(separator: "/"))
      components = components.dropLast()
    }
  }
  let root = URL(fileURLWithPath: Context.packageDirectory).appendingPathComponent(path)
  return parents.sorted().flatMap { parent in
    let entries =
      (try? FileManager.default.contentsOfDirectory(
        atPath: root.appendingPathComponent(parent).path)) ?? []
    return entries.sorted().compactMap { entry in
      let entryPath = parent.isEmpty ? entry : "\(parent)/\(entry)"
      return entry.hasPrefix(".") || sources.contains(entryPath) || parents.contains(entryPath)
        ? nil : entryPath
    }
  }
}
