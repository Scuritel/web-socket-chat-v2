import './App.css'
import PluginManager from './components/PluginManager'

function App() {
  return (
    <div className="app">
      <header className="app-header">
        <h1>🔌 WebSocket Chat - Plugin Manager</h1>
        <p className="subtitle">Manage and configure server plugins (.so/.dll)</p>
      </header>

      <main className="app-main">
        <PluginManager />
      </main>
    </div>
  )
}

export default App
