import { useState } from 'react'
import './LibraryLoader.css'

interface LoadedLibrary {
  id: string
  name: string
  type: 'wasm' | 'native'
  exports: string[]
  state: Record<string, any>
}

function LibraryLoader() {
  const [libraries, setLibraries] = useState<LoadedLibrary[]>([])
  const [loading, setLoading] = useState(false)
  const [message, setMessage] = useState<{type: 'success' | 'error', text: string} | null>(null)
  const [selectedLib, setSelectedLib] = useState<LoadedLibrary | null>(null)
  const [functionName, setFunctionName] = useState('')
  const [functionArgs, setFunctionArgs] = useState('')
  const [functionResult, setFunctionResult] = useState<any>(null)

  const showMessage = (type: 'success' | 'error', text: string) => {
    setMessage({ type, text })
    setTimeout(() => setMessage(null), 3000)
  }

  const handleFileUpload = async (e: React.ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0]
    if (!file) return

    setLoading(true)
    try {
      // For WASM files, we can load them directly in the browser
      if (file.name.endsWith('.wasm')) {
        const arrayBuffer = await file.arrayBuffer()
        const wasmModule = await WebAssembly.instantiate(arrayBuffer)
        
        const exports = Object.keys(wasmModule.instance.exports)
        const newLib: LoadedLibrary = {
          id: Date.now().toString(),
          name: file.name,
          type: 'wasm',
          exports: exports,
          state: { module: wasmModule.instance }
        }
        
        setLibraries([...libraries, newLib])
        showMessage('success', `WASM module ${file.name} loaded`)
      } else {
        // For .so/.dll files, we need server-side handling or Emscripten compilation
        showMessage('error', 'Native .so/.dll files need to be compiled to WASM first')
      }
    } catch (error: any) {
      showMessage('error', error.message || 'Failed to load library')
    } finally {
      setLoading(false)
      e.target.value = ''
    }
  }

  const unloadLibrary = (libId: string) => {
    setLibraries(libraries.filter(lib => lib.id !== libId))
    if (selectedLib?.id === libId) {
      setSelectedLib(null)
    }
    showMessage('success', 'Library unloaded')
  }

  const callFunction = () => {
    if (!selectedLib) return

    try {
      const func = (selectedLib.state.module.exports as any)[functionName]
      if (!func) {
        showMessage('error', `Function ${functionName} not found`)
        return
      }

      const args = functionArgs ? JSON.parse(`[${functionArgs}]`) : []
      const result = func(...args)
      
      setFunctionResult(result)
      showMessage('success', 'Function executed successfully')
    } catch (error: any) {
      showMessage('error', error.message || 'Function call failed')
    }
  }

  const inspectLibrary = (lib: LoadedLibrary) => {
    setSelectedLib(lib)
    setFunctionName('')
    setFunctionArgs('')
    setFunctionResult(null)
  }

  return (
    <div className="library-loader">
      {message && (
        <div className={`message ${message.type}`}>
          {message.text}
        </div>
      )}

      <div className="loader-section">
        <h2>📚 Load Library</h2>
        <p className="hint">
          Upload WASM files directly. For .so/.dll files, compile them to WASM using Emscripten first.
        </p>
        <label className="upload-btn">
          <input
            type="file"
            accept=".wasm,.so,.dll"
            onChange={handleFileUpload}
            disabled={loading}
          />
          {loading ? 'Loading...' : 'Choose Library File'}
        </label>
      </div>

      <div className="libraries-container">
        <div className="libraries-list">
          <h2>🔌 Loaded Libraries</h2>
          {libraries.length === 0 ? (
            <p className="empty-state">No libraries loaded</p>
          ) : (
            <div className="lib-cards">
              {libraries.map((lib) => (
                <div 
                  key={lib.id} 
                  className={`lib-card ${selectedLib?.id === lib.id ? 'selected' : ''}`}
                  onClick={() => inspectLibrary(lib)}
                >
                  <div className="lib-header">
                    <h3>{lib.name}</h3>
                    <span className="lib-type">{lib.type.toUpperCase()}</span>
                  </div>
                  <p className="lib-exports">{lib.exports.length} exports</p>
                  <button
                    className="btn btn-danger-sm"
                    onClick={(e) => {
                      e.stopPropagation()
                      unloadLibrary(lib.id)
                    }}
                  >
                    Unload
                  </button>
                </div>
              ))}
            </div>
          )}
        </div>

        {selectedLib && (
          <div className="library-inspector">
            <h2>🔍 Library Inspector: {selectedLib.name}</h2>
            
            <div className="exports-section">
              <h3>Exported Functions</h3>
              <ul className="exports-list">
                {selectedLib.exports.map((exp) => (
                  <li 
                    key={exp}
                    onClick={() => setFunctionName(exp)}
                    className={functionName === exp ? 'selected' : ''}
                  >
                    {exp}
                  </li>
                ))}
              </ul>
            </div>

            <div className="function-tester">
              <h3>Function Tester</h3>
              <div className="form-group">
                <label>Function Name:</label>
                <input
                  type="text"
                  value={functionName}
                  onChange={(e) => setFunctionName(e.target.value)}
                  placeholder="e.g. add, multiply"
                />
              </div>
              <div className="form-group">
                <label>Arguments (comma-separated):</label>
                <input
                  type="text"
                  value={functionArgs}
                  onChange={(e) => setFunctionArgs(e.target.value)}
                  placeholder="e.g. 5, 10"
                />
              </div>
              <button className="btn btn-primary" onClick={callFunction}>
                Call Function
              </button>

              {functionResult !== null && (
                <div className="result-box">
                  <strong>Result:</strong>
                  <pre>{JSON.stringify(functionResult, null, 2)}</pre>
                </div>
              )}
            </div>

            <div className="state-viewer">
              <h3>Library State</h3>
              <pre className="state-json">
                {JSON.stringify(
                  { 
                    id: selectedLib.id, 
                    name: selectedLib.name,
                    type: selectedLib.type,
                    exportsCount: selectedLib.exports.length 
                  }, 
                  null, 
                  2
                )}
              </pre>
            </div>
          </div>
        )}
      </div>
    </div>
  )
}

export default LibraryLoader
