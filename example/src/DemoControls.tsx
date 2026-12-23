import { useContext, useEffect, useEffectEvent, useState, type ReactNode } from 'react'
import {
  color,
  useGodotFrameStats,
  useGodotSignal,
  vec2,
  wrapGodotObject,
  type Godot,
  type GodotColor,
  type GodotInstance,
} from 'nitro-ui-godot'
import { Text, View } from 'nitro-ui-renderer'

import { Button, HoldButton, RunAction, Toggle, useTap } from './Button'
import type { BridgeTest, Main, PerfStress, Sandbox, Scene3D } from './showcase'
import { theme } from './theme'

interface DemoControlsProps {
  godot: GodotInstance
  demoKey: Main['activeDemo']
  node: Godot.Node
}

export function DemoControls({ godot, demoKey, node }: DemoControlsProps) {
  switch (demoKey) {
    case 'sandbox_2d':
      return <SandboxControls godot={godot} sandbox={wrapGodotObject<Sandbox>(node)} />
    case 'scene_3d':
      return <SceneControls scene={wrapGodotObject<Scene3D>(node)} />
    case 'bridge_test':
      return <BridgeControls bridge={wrapGodotObject<BridgeTest>(node)} />
    case 'perf_stress':
      return <StressControls godot={godot} stress={wrapGodotObject<PerfStress>(node)} />
  }
}

function Heading({ title, detail }: { title: string; detail?: string }) {
  return (
    <View layout={{ flexDirection: 'row', alignItems: 'center', gap: 8 }}>
      <Text layout={{ flex: 1 }} fontSize={19} fontWeight="bold" color={theme.text}>
        {title}
      </Text>
      {detail !== undefined && (
        <Text color={theme.mint} fontSize={14} fontWeight="semibold">
          {detail}
        </Text>
      )}
    </View>
  )
}

function Hint({ children }: { children: string }) {
  return (
    <Text color={theme.muted} fontSize={14}>
      {children}
    </Text>
  )
}

function Row({ label, children }: { label?: string; children: ReactNode }) {
  return (
    <View layout={{ flexDirection: 'row', gap: 7 }}>
      {label !== undefined && (
        <Text
          layout={{ width: 78, alignSelf: 'center' }}
          fontSize={14}
          color={theme.muted}
          fontWeight="medium"
        >
          {label}
        </Text>
      )}
      {children}
    </View>
  )
}

function SandboxControls({ godot, sandbox }: { godot: GodotInstance; sandbox: Sandbox }) {
  const [score, setScore] = useState(() => sandbox.score)
  const [bodyCount, setBodyCount] = useState(() => sandbox.bodyCount)
  const [gravity, setGravity] = useState(() => sandbox.gravityScale !== 0)
  const [bounce, setBounce] = useState(() => sandbox.bounce > 0)
  useGodotSignal(sandbox, 'score_changed', (next) => setScore(Number(next)))
  useGodotSignal(sandbox, 'body_spawned', (count) => setBodyCount(Number(count)))
  useGodotSignal(sandbox, 'bodies_cleared', () => setBodyCount(0))

  const run = useContext(RunAction)
  // Seed each new sandbox once, after the body counter is connected.
  const populate = useEffectEvent(() => {
    run(() => {
      if (sandbox.bodyCount === 0) sandbox.spawnRandom(8)
    })
  })
  useEffect(() => populate(), [])

  function press(action: string) {
    return (isPressed: boolean) => {
      if (godot.isStarted) godot.dispatchAction(action, isPressed)
    }
  }

  function spawn(shape: 'ball' | 'box') {
    // Preserve the default mix of shapes when spawning by touch or firing.
    const previous = sandbox.spawnShape
    sandbox.set('spawn_shape', shape)
    try {
      sandbox.spawnRandom(1)
    } finally {
      sandbox.set('spawn_shape', previous)
    }
  }

  function explode() {
    const size = sandbox.getPlayfieldSize()
    sandbox.explode(sandbox.getGoalPosition(), Math.hypot(size.x, size.y), 1400)
  }

  return (
    <>
      <Heading title="2D Physics" detail={`Score  ${score}    Bodies  ${bodyCount}`} />
      <Hint>Tap to spawn. Drag bodies into the green goal.</Hint>
      <Row>
        <Button title="Spawn ball" tone="primary" onPress={() => spawn('ball')}>
          <View
            layout={{ width: 13, height: 13 }}
            style={{ background: theme.ink, cornerRadius: 7 }}
          />
        </Button>
        <Button title="Spawn box" tone="primary" onPress={() => spawn('box')}>
          <View
            layout={{ width: 12, height: 12 }}
            style={{ background: theme.ink, cornerRadius: 2, rotate: 15 }}
          />
        </Button>
      </Row>
      <Row>
        <Button title="Explode" tone="warm" onPress={explode} />
        <Button
          title="Clear"
          onPress={() => {
            sandbox.clearBodies()
            sandbox.resetScore()
          }}
        />
      </Row>
      <Row>
        <Toggle
          title="Gravity"
          enabled={gravity}
          onPress={() => {
            sandbox.set('gravity_scale', gravity ? 0 : 1)
            setGravity(!gravity)
          }}
        />
        <Toggle
          title="Bounce"
          enabled={bounce}
          onPress={() => {
            sandbox.set('bounce', bounce ? 0 : 0.55)
            setBounce(!bounce)
          }}
        />
      </Row>
      <Row>
        <HoldButton title="Left" onPressedChange={press('move_left')} />
        <HoldButton title="Right" onPressedChange={press('move_right')} />
        <HoldButton title="Jump" onPressedChange={press('jump')} />
        <HoldButton title="Fire" onPressedChange={press('fire')} />
      </Row>
    </>
  )
}

const palette = ['#ff7359', '#ffca62', '#51e3bc', '#598cff', '#c893ff']

function hex(value: GodotColor) {
  const channels = [value.r, value.g, value.b]
  return (
    '#' +
    channels
      .map((channel) =>
        Math.round(channel * 255)
          .toString(16)
          .padStart(2, '0'),
      )
      .join('')
  )
}

function Swatch({
  shade,
  selected,
  onPress,
}: {
  shade: string
  selected: boolean
  onPress: () => void
}) {
  const gestures = useTap(onPress)
  return (
    <View
      gestureRecognizers={gestures}
      layout={{ flex: 1, minHeight: 44, alignItems: 'center', justifyContent: 'center' }}
    >
      <View
        layout={{ width: 32, height: 32, borderWidth: 2, padding: 3 }}
        style={{ borderColor: selected ? theme.text : theme.panel, cornerRadius: 16 }}
      >
        <View layout={{ flex: 1 }} style={{ background: shade, cornerRadius: 12 }} />
      </View>
    </View>
  )
}

function ColorRow({
  scene,
  property,
  label,
}: {
  scene: Scene3D
  property: 'object_color' | 'shader_color'
  label: string
}) {
  const [current, setCurrent] = useState(() =>
    hex(property === 'object_color' ? scene.objectColor : scene.shaderColor),
  )
  function select(shade: string) {
    const rgb = Number.parseInt(shade.slice(1), 16)
    scene.set(property, color((rgb >> 16) / 255, ((rgb >> 8) & 255) / 255, (rgb & 255) / 255))
    setCurrent(shade)
  }
  return (
    <Row label={label}>
      {palette.map((shade) => (
        <Swatch
          key={shade}
          shade={shade}
          selected={current === shade}
          onPress={() => select(shade)}
        />
      ))}
    </Row>
  )
}

function SceneControls({ scene }: { scene: Scene3D }) {
  const [selected, setSelected] = useState<string>()
  const [speed, setSpeed] = useState(() => scene.rotationSpeed)
  const [wobble, setWobble] = useState(() => scene.wobbleAmount > 0)
  useGodotSignal(scene, 'object_selected', (name) => {
    if (typeof name === 'string') setSelected(name)
  })

  function adjust(delta: number) {
    const next = Math.round((speed + delta) * 10) / 10
    scene.set('rotation_speed', next)
    setSpeed(next)
  }

  return (
    <>
      <Heading title="3D Scene" detail={selected} />
      <Hint>Drag to orbit, pinch to zoom or tap to select.</Hint>
      <Row label="Rotation">
        <Button title="−" onPress={() => adjust(-0.2)} />
        <Text
          layout={{ alignSelf: 'center', width: 86 }}
          textAlign="center"
          fontWeight="semibold"
          fontSize={14}
          color={theme.text}
        >
          {`${speed.toFixed(1)} rad/s`}
        </Text>
        <Button title="+" onPress={() => adjust(0.2)} />
      </Row>
      <ColorRow label="Object" property="object_color" scene={scene} />
      <ColorRow label="Shader" property="shader_color" scene={scene} />
      <Row>
        <Toggle
          title="Wobble"
          enabled={wobble}
          onPress={() => {
            scene.set('wobble_amount', wobble ? 0 : 0.08)
            setWobble(!wobble)
          }}
        />
        <Button title="Reset camera" onPress={() => scene.resetCamera()} />
      </Row>
    </>
  )
}

interface Result {
  id: number
  message: string
}

function BridgeControls({ bridge }: { bridge: BridgeTest }) {
  const [results, setResults] = useState<Result[]>([])
  function log(message: string) {
    setResults((previous) => [
      { id: (previous[0]?.id ?? 0) + 1, message: message },
      ...previous.slice(0, 3),
    ])
  }
  useGodotSignal(bridge, 'ping', (message, seq) => {
    if (typeof message === 'string' && typeof seq === 'number') log(`ping #${seq}  ·  ${message}`)
  })

  function fillAndSum() {
    // get_test_buffer calls fill_buffer(256). Read its shared memory without copying.
    const buffer = bridge.raw.getPackedByteArray('get_test_buffer')
    const sum = bridge.sumBuffer(buffer)
    log(`PackedByteArray  ·  ${buffer.byteLength} B  ·  sum ${sum}`)
  }

  return (
    <>
      <Heading title="Bridge Playground" />
      <View
        layout={{ minHeight: 100, padding: 12, gap: 4 }}
        style={{ background: theme.ink, cornerRadius: 10 }}
      >
        {results.length === 0 && <Hint>Run a call to see its result here.</Hint>}
        {results.map(({ id, message }, index) => (
          <View key={id} layout={{ flexDirection: 'row', gap: 10 }}>
            <Text fontSize={13} color={theme.muted}>
              {String(id).padStart(2, '0')}
            </Text>
            <Text
              layout={{ flex: 1 }}
              fontSize={13}
              fontWeight="medium"
              color={index === 0 ? theme.mint : theme.text}
            >
              {message}
            </Text>
          </View>
        ))}
      </View>
      <Row>
        <Button
          title="Echo"
          onPress={() => log(`echo  →  ${JSON.stringify(bridge.echoValue('Hello, NitroUI!'))}`)}
        />
        <Button
          title="Math"
          onPress={() => log(`12.5 + 7.25  =  ${bridge.addNumbers(12.5, 7.25)}`)}
        />
        <Button
          title="Vector2"
          onPress={() => {
            const distance = bridge.computeDistance(vec2(0, 0), vec2(3, 4))
            log(`Vector2 (0, 0) → (3, 4)  ·  distance ${distance}`)
          }}
        />
      </Row>
      <Row>
        <Button title="Fill + sum" onPress={fillAndSum} />
        <Button
          title="Spawn child"
          onPress={() => log(`Spawned  →  ${bridge.spawnChild('Kid').name}`)}
        />
        <Button title="Emit signal" onPress={() => bridge.triggerSignal('Hello from NitroUI')} />
      </Row>
      <Row>
        <Button
          title="Reset bridge"
          tone="quiet"
          onPress={() => {
            bridge.reset()
            setResults([])
          }}
        />
      </Row>
    </>
  )
}

const stressModes = [
  { mode: 'nodes', title: 'Nodes' },
  { mode: 'physics', title: 'Physics' },
  { mode: 'multimesh', title: 'MultiMesh' },
] as const

function Metric({ label, value }: { label: string; value?: string }) {
  return (
    <View layout={{ flex: 1, gap: 2, alignItems: 'center' }}>
      <Text color={theme.muted} fontSize={12}>
        {label}
      </Text>
      <Text color={theme.text} fontSize={15} fontWeight="semibold">
        {value ?? '—'}
      </Text>
    </View>
  )
}

function memory(bytes: number | undefined) {
  return bytes === undefined ? undefined : `${(bytes / 1_048_576).toFixed(1)} MiB`
}

function FrameStats({ godot }: { godot: GodotInstance }) {
  const stats = useGodotFrameStats(godot, 500)
  return (
    <View
      layout={{ paddingVertical: 10, gap: 9 }}
      style={{ background: theme.ink, cornerRadius: 10 }}
    >
      <Row>
        <Metric label="FPS" value={godot.isPaused ? 'Paused' : stats?.fps.toFixed(0)} />
        <Metric label="Process" value={stats && `${stats.processTimeMs.toFixed(2)} ms`} />
        <Metric label="Physics" value={stats && `${stats.physicsTimeMs.toFixed(2)} ms`} />
      </Row>
      <Row>
        <Metric label="Draw calls" value={stats?.drawCallCount.toString()} />
        <Metric label="Static mem" value={memory(stats?.staticMemoryBytes || undefined)} />
        <Metric label="Video mem" value={memory(stats?.videoMemoryBytes)} />
      </Row>
    </View>
  )
}

function StressControls({ godot, stress }: { godot: GodotInstance; stress: PerfStress }) {
  const [currentMode, setCurrentMode] = useState(() => stress.mode)
  const [entityCount, setEntityCount] = useState(() => stress.entityCount)
  const [cap, setCap] = useState(60)
  useGodotSignal(stress, 'entity_count_changed', (count) => setEntityCount(Number(count)))

  // Limit the benchmark only. The other scenes follow the display refresh rate.
  useEffect(() => {
    if (!godot.isStarted) return undefined
    godot.setMaxFps(60)
    return () => {
      if (godot.isStarted) godot.setMaxFps(0)
    }
  }, [godot])

  return (
    <>
      <Heading title="Performance HUD" detail={`${entityCount} entities`} />
      <FrameStats godot={godot} />
      <Row>
        {stressModes.map(({ mode, title }) => (
          <Button
            key={mode}
            title={title}
            isSelected={mode === currentMode}
            onPress={() => {
              stress.set('mode', mode)
              setCurrentMode(mode)
            }}
          />
        ))}
      </Row>
      <Row label="Entities">
        {[200, 1000, 3000].map((count) => (
          <Button
            key={count}
            title={String(count)}
            isSelected={count === entityCount}
            onPress={() => stress.setEntityCount(count)}
          />
        ))}
      </Row>
      <Row label="Max FPS">
        {[30, 60, 120].map((fps) => (
          <Button
            key={fps}
            title={String(fps)}
            isSelected={cap === fps}
            onPress={() => {
              godot.setMaxFps(fps)
              setCap(fps)
            }}
          />
        ))}
      </Row>
    </>
  )
}
