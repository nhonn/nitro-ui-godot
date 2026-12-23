import {
  createContext,
  useContext,
  useEffect,
  useEffectEvent,
  useLayoutEffect,
  useRef,
  useState,
  type ReactNode,
} from 'react'
import {
  GestureRecognizerState,
  LongPressGestureRecognizer,
  TapGestureRecognizer,
  Text,
  View,
  type GestureRecognizer,
} from 'nitro-ui-renderer'

import { theme } from './theme'

// The panel checks the current scene before dispatching taps to its controls.
export const RunAction = createContext<(action: () => void) => void>((action) => action())

export function useTap(onPress: () => void) {
  const run = useContext(RunAction)
  // Replacing the recognizer during a touch would lose the tap.
  const latest = useRef(onPress)
  useLayoutEffect(() => {
    latest.current = () => run(onPress)
    return () => {
      latest.current = () => {}
    }
  }, [onPress, run])
  const [gestures] = useState(() => {
    const tap = new TapGestureRecognizer()
    tap.onTap = (_, view) => {
      view.setScale(0.96, 0.96, 1)
      view.animateSpring(0.2, 0.85, () => view.setScale(1, 1, 1)).startAnimation()
      latest.current()
    }
    return [tap]
  })
  return gestures
}

type Tone = 'normal' | 'primary' | 'warm' | 'quiet'

const tones = {
  normal: { background: theme.button, text: theme.text },
  primary: { background: theme.accent, text: theme.ink },
  warm: { background: '#422d28', text: theme.amber },
  quiet: { background: theme.ink, text: theme.muted },
}

interface ButtonFaceProps {
  title: string
  tone?: Tone
  gestures: GestureRecognizer[]
  children?: ReactNode
}

function ButtonFace({ title, tone = 'normal', gestures, children }: ButtonFaceProps) {
  const colors = tones[tone]
  return (
    <View
      gestureRecognizers={gestures}
      style={{ cornerRadius: 10, background: colors.background }}
      layout={{
        flex: 1,
        minHeight: 44,
        flexDirection: 'row',
        gap: 6,
        paddingHorizontal: 4,
        alignItems: 'center',
        justifyContent: 'center',
      }}
    >
      {children}
      <Text
        color={colors.text}
        fontSize={14}
        fontWeight="semibold"
        textAlign="center"
        layout={{ flexShrink: 1 }}
      >
        {title}
      </Text>
    </View>
  )
}

interface ButtonProps {
  title: string
  tone?: Tone
  isSelected?: boolean
  onPress: () => void
  children?: ReactNode
}

export function Button({ title, tone, isSelected, onPress, children }: ButtonProps) {
  const gestures = useTap(onPress)
  return (
    <ButtonFace title={title} tone={isSelected ? 'primary' : tone} gestures={gestures}>
      {children}
    </ButtonFace>
  )
}

export function Toggle({
  title,
  enabled,
  onPress,
}: {
  title: string
  enabled: boolean
  onPress: () => void
}) {
  const gestures = useTap(onPress)
  return (
    <View
      gestureRecognizers={gestures}
      layout={{
        flex: 1,
        flexDirection: 'row',
        alignItems: 'center',
        paddingHorizontal: 12,
        minHeight: 44,
      }}
      style={{ background: theme.button, cornerRadius: 10 }}
    >
      <Text layout={{ flex: 1 }} color={theme.text} fontSize={14} fontWeight="semibold">
        {title}
      </Text>
      <View
        layout={{
          width: 34,
          height: 20,
          padding: 3,
          alignItems: enabled ? 'flex-end' : 'flex-start',
        }}
        style={{ background: enabled ? theme.mint : '#57647e', cornerRadius: 10 }}
      >
        <View
          layout={{ width: 14, height: 14 }}
          style={{ background: enabled ? theme.ink : theme.text, cornerRadius: 7 }}
        />
      </View>
    </View>
  )
}

interface HoldButtonProps {
  title: string
  onPressedChange: (isPressed: boolean) => void
}

/** A button for game input, which lasts as long as the finger is down. */
export function HoldButton({ title, onPressedChange }: HoldButtonProps) {
  const [isPressed, setIsPressed] = useState(false)
  const handlePressedChange = useEffectEvent(onPressedChange)
  const [gestures] = useState(() => {
    const press = new LongPressGestureRecognizer()
    press.minimumPressDuration = 0
    // A thumb that slides off the button still holds it.
    press.allowableMovement = 10_000
    press.onLongPress = ({ state }) =>
      setIsPressed(
        state === GestureRecognizerState.Began || state === GestureRecognizerState.Changed,
      )
    return [press]
  })
  useEffect(() => {
    if (!isPressed) return undefined
    handlePressedChange(true)
    // Also releases a button that is unmounted while it is held.
    return () => handlePressedChange(false)
  }, [isPressed])
  return <ButtonFace title={title} tone={isPressed ? 'primary' : 'normal'} gestures={gestures} />
}
