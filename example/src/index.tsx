import { Appearance, registerApp } from 'nitro-ui-renderer'

import { App } from './App'

// Match system controls and status bar contrast to the dark viewport.
Appearance.setColorScheme('dark')
registerApp(App)
