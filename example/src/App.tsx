import { useEffect, useLayoutEffect, useState } from 'react'
import { GodotView, useGodotEngine, useGodotSignal, type GodotInstance } from 'nitro-ui-godot'
import {
  ScrollView,
  ScrollViewContent,
  Text,
  useRootContext,
  useSafeAreaInsets,
  View,
} from 'nitro-ui-renderer'

import { Button, RunAction } from './Button'
import { DemoControls } from './DemoControls'
import { demos, engineOptions, findMain, type Main } from './showcase'
import { theme } from './theme'

export function App() {
  const insets = useSafeAreaInsets()
  const root = useRootContext()
  const [size, setSize] = useState<{ width: number; height: number }>(() => root.view.getFrame())
  useLayoutEffect(() => {
    const subscription = root.addOnSizeChangedListener(setSize)
    return () => subscription.remove()
  }, [root])
  const width = size.width - insets.left - insets.right
  const height = size.height - insets.top - insets.bottom
  const wide = width >= 540 && width > height

  const { instance, isPaused, error, start, pause, resume } = useGodotEngine(engineOptions)
  const [viewError, setViewError] = useState<Error>()
  const [ready, setReady] = useState(false)
  const [surface, setSurface] = useState(0)
  const running = instance?.isStarted === true
  const message = error?.message ?? viewError?.message
  let status: string
  if (message) status = 'Error'
  else if (!running) status = 'Stopped'
  else if (isPaused) status = 'Paused'
  else status = ready ? 'Live' : 'Starting'

  return (
    <View
      style={{ background: theme.ink }}
      layout={{
        flex: 1,
        paddingTop: insets.top,
        paddingBottom: insets.bottom,
        paddingLeft: insets.left,
        paddingRight: insets.right,
      }}
    >
      <View
        layout={{
          flexDirection: 'row',
          alignItems: 'center',
          gap: width < 360 ? 7 : 12,
          paddingHorizontal: 14,
          paddingVertical: 6,
        }}
      >
        <View
          layout={{ flexDirection: 'row', alignItems: 'center', gap: 3 }}
          style={{ rotate: 20 }}
        >
          {[14, 27, 20].map((bar) => (
            <View
              key={bar}
              layout={{ width: 5, height: bar }}
              style={{ background: bar === 27 ? theme.mint : theme.accent, cornerRadius: 3 }}
            />
          ))}
        </View>
        <View layout={{ flex: 1 }}>
          <Text color={theme.accent} fontWeight="bold" fontSize={11}>
            NITROUI
          </Text>
          <Text color={theme.text} fontWeight="bold" fontSize={18} numberOfLines={1}>
            Godot Engine
          </Text>
        </View>
        <View layout={{ flexDirection: 'row', gap: 6, alignItems: 'center' }}>
          <View
            layout={{ width: 7, height: 7 }}
            style={{ background: status === 'Live' ? theme.mint : theme.amber, cornerRadius: 4 }}
          />
          <Text color={theme.muted} fontSize={13} fontWeight="medium">
            {status}
          </Text>
        </View>
        <View layout={{ width: 76, height: 44 }}>
          {running ? (
            <Button
              title={isPaused ? 'Resume' : 'Pause'}
              isSelected={isPaused}
              onPress={isPaused ? resume : pause}
            />
          ) : (
            <Button title="Start" tone="primary" onPress={start} />
          )}
        </View>
      </View>
      {message !== undefined && (
        <View
          layout={{
            flexDirection: 'row',
            alignItems: 'center',
            gap: 8,
            paddingHorizontal: 14,
            paddingBottom: 8,
          }}
        >
          <Text color={theme.error} fontSize={14} layout={{ flex: 1 }} numberOfLines={3}>
            {message}
          </Text>
          {viewError !== undefined && (
            <View layout={{ width: 76, height: 44 }}>
              <Button
                title="Retry"
                onPress={() => {
                  setViewError(undefined)
                  setReady(false)
                  setSurface((current) => current + 1)
                }}
              />
            </View>
          )}
        </View>
      )}
      <View layout={{ flex: 1, flexDirection: wide ? 'row' : 'column' }}>
        <GodotView
          key={surface}
          layout={{ flex: 1 }}
          touchEnabled={running && !isPaused}
          onReady={() => {
            setReady(true)
            setViewError(undefined)
          }}
          onSurfaceLost={() => setReady(false)}
          onError={setViewError}
        />
        <View
          style={{ background: theme.panel }}
          layout={
            wide
              ? { width: Math.min(420, Math.max(304, width * 0.43)) }
              : { height: '54%', maxHeight: 384 }
          }
        >
          {running ? (
            <Showcase godot={instance} />
          ) : (
            <Notice
              text={
                error
                  ? 'Check the bundled project and tap Start to retry.'
                  : 'Tap Start to load the showcase.'
              }
            />
          )}
        </View>
      </View>
    </View>
  )
}

function Notice({ text }: { text: string }) {
  return (
    <Text color={theme.muted} fontSize={15} textAlign="center" layout={{ padding: 24 }}>
      {text}
    </Text>
  )
}

function Showcase({ godot }: { godot: GodotInstance }) {
  const [main, setMain] = useState<Main>()
  const [failure, setFailure] = useState<string>()

  useLayoutEffect(() => {
    if (main !== undefined || failure !== undefined) return undefined
    let timer: ReturnType<typeof setTimeout> | undefined
    let retries = 0
    function connect() {
      if (!godot.isStarted) return
      try {
        const node = findMain(godot)
        if (node?.getDemo()?.raw.isValid()) {
          node.set('menu_visible', false)
          setMain(node)
        } else if (retries++ < 40) {
          timer = setTimeout(connect, 100)
        } else {
          setFailure('Waiting for /root/Main and its demo.')
        }
      } catch (cause) {
        setFailure(String(cause))
      }
    }
    connect()
    return () => clearTimeout(timer)
  }, [godot, main, failure])

  useEffect(() => {
    if (!godot.isStarted) return undefined
    return godot.onError(({ message }) => setFailure(message))
  }, [godot])

  return (
    <View
      layout={{
        flex: 1,
        width: '100%',
        maxWidth: 600,
        alignSelf: 'center',
        paddingHorizontal: 12,
        paddingTop: 10,
      }}
    >
      {failure !== undefined && (
        <View layout={{ flexDirection: 'row', gap: 8, alignItems: 'center', marginBottom: 8 }}>
          <Text color={theme.error} fontSize={13} numberOfLines={3} layout={{ flex: 1 }}>
            {failure}
          </Text>
          <View layout={{ width: 76, height: 44 }}>
            <Button title={main ? 'Dismiss' : 'Retry'} onPress={() => setFailure(undefined)} />
          </View>
        </View>
      )}
      {main?.raw.isValid() ? (
        <DemoPicker godot={godot} main={main} onError={setFailure} />
      ) : (
        failure === undefined && <Notice text="Loading the showcase…" />
      )}
    </View>
  )
}

function readDemo(main: Main) {
  const node = main.getDemo()
  if (!node?.raw.isValid()) return undefined
  return { key: main.activeDemo, node: node, id: String(node.raw.getInstanceId()) }
}

function DemoPicker({
  godot,
  main,
  onError,
}: {
  godot: GodotInstance
  main: Main
  onError: (message: string) => void
}) {
  // Read the actual scene on reload. Even reloading the same tab replaces its node.
  const [demo, setDemo] = useState(() => readDemo(main))
  useGodotSignal(main, 'demo_changed', () => {
    if (godot.isStarted && main.raw.isValid()) setDemo(readDemo(main))
  })

  function run(action: () => void) {
    if (!godot.isStarted || !main.raw.isValid()) return
    try {
      action()
    } catch (cause) {
      onError(String(cause))
    }
  }

  return (
    <RunAction value={run}>
      <View
        layout={{ flexDirection: 'row', gap: 4, padding: 4 }}
        style={{ background: theme.ink, cornerRadius: 14 }}
      >
        {demos.map(({ key, title }) => (
          <Button
            key={key}
            title={title}
            tone="quiet"
            isSelected={key === demo?.key}
            onPress={() => {
              if (key === demo?.key) return
              if (!main.showDemo(key)) {
                onError(`Could not load the ${title} demo.`)
              } else if (godot.isPaused) {
                godot.resume()
              }
            }}
          />
        ))}
      </View>
      {demo?.node.raw.isValid() && (
        <ScrollView key={demo.id} contentInsetAdjustmentBehavior="never">
          <ScrollViewContent
            layout={{ gap: 9, paddingTop: 14, paddingBottom: 14, paddingHorizontal: 2 }}
          >
            <RunAction
              value={(action) => {
                if (demo.node.raw.isValid()) run(action)
              }}
            >
              <DemoControls godot={godot} demoKey={demo.key} node={demo.node} />
            </RunAction>
          </ScrollViewContent>
        </ScrollView>
      )}
    </RunAction>
  )
}
