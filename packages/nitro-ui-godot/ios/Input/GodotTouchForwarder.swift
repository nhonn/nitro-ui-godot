internal import NitroUiGodotCore
internal import UIKit

/// Sends the touches of a view to the window it shows.
final class GodotTouchForwarder {
  private struct ActiveTouch {
    let id: Int32
    var position: CGPoint
    var pressure: Double
  }

  private weak var view: GodotSurfaceView?
  private var activeTouches: [ObjectIdentifier: ActiveTouch] = [:]
  var windowName: String?

  init(view: GodotSurfaceView) {
    self.view = view
  }

  var isIdle: Bool { activeTouches.isEmpty }

  func begin(_ touches: Set<UITouch>) {
    for touch in touches {
      let active = makeTouch(touch, id: nextId())
      activeTouches[ObjectIdentifier(touch)] = active
      send(active, phase: NITRO_GODOT_TOUCH_BEGAN, isDoubleTap: touch.tapCount > 0 && touch.tapCount % 2 == 0)
    }
  }

  func move(_ touches: Set<UITouch>) {
    for touch in touches {
      let key = ObjectIdentifier(touch)
      guard let previous = activeTouches[key] else { continue }
      let active = makeTouch(touch, id: previous.id)
      activeTouches[key] = active
      // Pressure changes of a resting finger are not a drag.
      if active.position != previous.position { send(active, phase: NITRO_GODOT_TOUCH_MOVED) }
    }
  }

  func end(_ touches: Set<UITouch>) {
    finish(touches, phase: NITRO_GODOT_TOUCH_ENDED)
  }

  func cancel(_ touches: Set<UITouch>) {
    finish(touches, phase: NITRO_GODOT_TOUCH_CANCELLED)
  }

  /// Cancels every finger. Their later events are ignored until they touch the view again.
  func cancelAll() {
    let touches = activeTouches.values
    activeTouches.removeAll()
    for touch in touches { send(touch, phase: NITRO_GODOT_TOUCH_CANCELLED) }
  }

  private func finish(_ touches: Set<UITouch>, phase: nitro_godot_touch_phase) {
    for touch in touches {
      guard let active = activeTouches.removeValue(forKey: ObjectIdentifier(touch)) else { continue }
      send(makeTouch(touch, id: active.id), phase: phase)
    }
  }

  /// Godot numbers fingers from 0 and expects the lowest free number.
  private func nextId() -> Int32 {
    let usedIds = Set(activeTouches.values.map(\.id))
    var id: Int32 = 0
    while usedIds.contains(id) { id += 1 }
    return id
  }

  private func makeTouch(_ touch: UITouch, id: Int32) -> ActiveTouch {
    let location = touch.preciseLocation(in: view)
    let scale = view?.surfaceScale ?? 1
    // Screens without pressure support report no maximum.
    let pressure = touch.maximumPossibleForce > 0 ? touch.force / touch.maximumPossibleForce : 1
    return ActiveTouch(
      id: id, position: CGPoint(x: location.x * scale, y: location.y * scale), pressure: min(max(pressure, 0), 1))
  }

  private func send(_ touch: ActiveTouch, phase: nitro_godot_touch_phase, isDoubleTap: Bool = false) {
    nitro_godot_input_touch(
      windowName, touch.id, phase, touch.position.x, touch.position.y, touch.pressure, isDoubleTap)
  }
}
