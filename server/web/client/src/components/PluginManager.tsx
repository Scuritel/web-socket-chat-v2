import { useState, useEffect } from 'react'
import './PluginManager.css'

interface Plugin {
  id: string
  name: string
  enabled: boolean
  commands: string[]
}

function PluginManager() {
  const [plugins, setPlugins] = useState<Plugin[]>([])
  const [loading, setLoading] = useState(false)
  const [message, setMessage] = useState<{type: 'success' | 'error', text: string} | null>(null)
  const [pluginFile, setPluginFile] = useState<File | null>(null)
  const [manifestFile, setManifestFile] = useState<File | null>(null)

  useEffect(() => {
    loadPlugins()
  }, [])

  const loadPlugins = async () => {
    try {
      const response = await fetch('/api/plugins')
      const data = await response.json()
      setPlugins(data.plugins || [])
    } catch (error) {
      showMessage('error', 'Failed to load plugins')
    }
  }

  const showMessage = (type: 'success' | 'error', text: string) => {
    setMessage({ type, text })
    setTimeout(() => setMessage(null), 3000)
  }

  const handleUpload = async () => {
    if (!pluginFile || !manifestFile) {
      showMessage('error', 'Please select both plugin file and manifest.json')
      return
    }

    const formData = new FormData()
    formData.append('plugin', pluginFile)
    formData.append('manifest', manifestFile)

    setLoading(true)
    try {
      const response = await fetch('/api/plugins/upload', {
        method: 'POST',
        body: formData,
      })
      const data = await response.json()
      
      if (response.ok) {
        showMessage('success', 'Plugin uploaded successfully')
        setPluginFile(null)
        setManifestFile(null)
        loadPlugins()
      } else {
        showMessage('error', data.error || 'Upload failed')
      }
    } catch (error) {
      showMessage('error', 'Network error')
    } finally {
      setLoading(false)
    }
  }

  const togglePlugin = async (pluginId: string, enabled: boolean) => {
    try {
      const response = await fetch(`/api/plugins/${pluginId}/${enabled ? 'disable' : 'enable'}`, {
        method: 'POST',
      })
      
      if (response.ok) {
        showMessage('success', `Plugin ${enabled ? 'disabled' : 'enabled'}`)
        loadPlugins()
      } else {
        showMessage('error', 'Failed to toggle plugin')
      }
    } catch (error) {
      showMessage('error', 'Network error')
    }
  }

  const deletePlugin = async (pluginId: string) => {
    if (!confirm('Are you sure you want to delete this plugin?')) return

    try {
      const response = await fetch(`/api/plugins/${pluginId}`, {
        method: 'DELETE',
      })
      
      if (response.ok) {
        showMessage('success', 'Plugin deleted')
        loadPlugins()
      } else {
        showMessage('error', 'Failed to delete plugin')
      }
    } catch (error) {
      showMessage('error', 'Network error')
    }
  }

  return (
    <div className="plugin-manager">
      {message && (
        <div className={`message ${message.type}`}>
          {message.text}
        </div>
      )}

      <div className="upload-section">
        <h2>📤 Upload Plugin</h2>
        <p className="upload-hint">Both files are required to upload a plugin</p>
        
        <div className="file-inputs">
          <div className="file-input-group">
            <label className="file-label">
              1. Plugin Library (.so/.dll)
            </label>
            <label className="file-select-btn">
              <input
                type="file"
                accept=".so,.dll"
                onChange={(e) => setPluginFile(e.target.files?.[0] || null)}
                disabled={loading}
              />
              <span className="file-name">
                {pluginFile ? pluginFile.name : 'Choose plugin file...'}
              </span>
            </label>
          </div>

          <div className="file-input-group">
            <label className="file-label">
              2. Manifest File (manifest.json)
            </label>
            <label className="file-select-btn">
              <input
                type="file"
                accept=".json"
                onChange={(e) => setManifestFile(e.target.files?.[0] || null)}
                disabled={loading}
              />
              <span className="file-name">
                {manifestFile ? manifestFile.name : 'Choose manifest.json...'}
              </span>
            </label>
          </div>
        </div>

        <button 
          className="upload-btn"
          onClick={handleUpload}
          disabled={loading || !pluginFile || !manifestFile}
        >
          {loading ? 'Uploading...' : 'Upload Plugin'}
        </button>
      </div>

      <div className="plugins-list">
        <h2>📦 Installed Plugins</h2>
        {plugins.length === 0 ? (
          <p className="empty-state">No plugins installed</p>
        ) : (
          <div className="plugins-grid">
            {plugins.map((plugin) => (
              <div key={plugin.id} className={`plugin-card ${plugin.enabled ? 'enabled' : 'disabled'}`}>
                <div className="plugin-header">
                  <h3>{plugin.name}</h3>
                  <span className={`status-badge ${plugin.enabled ? 'active' : 'inactive'}`}>
                    {plugin.enabled ? '● Active' : '○ Inactive'}
                  </span>
                </div>
                
                <div className="plugin-body">
                  <p className="plugin-id">ID: {plugin.id}</p>
                  {plugin.commands && plugin.commands.length > 0 && (
                    <div className="commands">
                      <strong>Commands:</strong>
                      <ul>
                        {plugin.commands.map((cmd) => (
                          <li key={cmd}>{cmd}</li>
                        ))}
                      </ul>
                    </div>
                  )}
                </div>

                <div className="plugin-actions">
                  <button
                    className={`btn ${plugin.enabled ? 'btn-warning' : 'btn-success'}`}
                    onClick={() => togglePlugin(plugin.id, plugin.enabled)}
                  >
                    {plugin.enabled ? 'Disable' : 'Enable'}
                  </button>
                  <button
                    className="btn btn-danger"
                    onClick={() => deletePlugin(plugin.id)}
                  >
                    Delete
                  </button>
                </div>
              </div>
            ))}
          </div>
        )}
      </div>
    </div>
  )
}

export default PluginManager
