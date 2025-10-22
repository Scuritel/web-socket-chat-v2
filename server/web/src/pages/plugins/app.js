// Plugin Management Application
const API_BASE = '/api/plugins';

const app = {
  plugins: [],
  loading: false,

  init() {
    console.log('Plugin Management UI initialized');
    this.loadPlugins();
  },

  async loadPlugins() {
    const loadingEl = document.getElementById('loading');
    const pluginsEl = document.getElementById('plugins');
    const messageEl = document.getElementById('message');

    try {
      this.loading = true;
      loadingEl.style.display = 'block';
      pluginsEl.innerHTML = '';
      messageEl.innerHTML = '';

      const response = await fetch(API_BASE);
      
      if (!response.ok) {
        throw new Error(`Failed to load plugins: ${response.statusText}`);
      }

      const data = await response.json();
      this.plugins = data.plugins || [];

      loadingEl.style.display = 'none';

      if (this.plugins.length === 0) {
        this.renderEmptyState();
      } else {
        this.renderPlugins();
      }
    } catch (error) {
      console.error('Error loading plugins:', error);
      loadingEl.style.display = 'none';
      this.showMessage(`Error loading plugins: ${error.message}`, 'error');
    } finally {
      this.loading = false;
    }
  },

  renderEmptyState() {
    const pluginsEl = document.getElementById('plugins');
    pluginsEl.innerHTML = `
      <div class="empty-state">
        <div class="empty-state-icon">📦</div>
        <h2>No Plugins Yet</h2>
        <p>Upload your first plugin to get started!</p>
        <button class="btn btn-primary" onclick="app.toggleUploadForm()">
          Upload Plugin
        </button>
      </div>
    `;
  },

  renderPlugins() {
    const pluginsEl = document.getElementById('plugins');
    
    pluginsEl.innerHTML = this.plugins.map(plugin => `
      <div class="plugin-card">
        <div class="plugin-header">
          <div>
            <div class="plugin-title">${this.escapeHtml(plugin.plugin_name || plugin.name || 'Unknown Plugin')}</div>
            <div class="plugin-id">${this.escapeHtml(plugin.plugin_id)}</div>
          </div>
          <span class="status-badge status-${plugin.enabled ? 'enabled' : (plugin.status || 'uploaded')}">
            ${plugin.enabled ? 'Enabled' : (plugin.status || 'Uploaded')}
          </span>
        </div>

        <div class="plugin-info">
          <div><strong>Version:</strong> ${this.escapeHtml(plugin.version || plugin.plugin_version || 'N/A')}</div>
          <div><strong>Uploaded:</strong> ${plugin.uploaded_at ? new Date(plugin.uploaded_at).toLocaleString() : 'Unknown'}</div>
          ${plugin.commands && plugin.commands.length > 0 ? `
            <div><strong>Commands:</strong> ${plugin.commands.map(cmd => this.escapeHtml(cmd)).join(', ')}</div>
          ` : ''}
        </div>

        <div class="plugin-actions">
          ${!plugin.enabled ? `
            <button class="btn btn-success" onclick="app.enablePlugin('${this.escapeHtml(plugin.plugin_id)}')">
              ▶️ Enable
            </button>
          ` : `
            <button class="btn btn-warning" onclick="app.disablePlugin('${this.escapeHtml(plugin.plugin_id)}')">
              ⏸️ Disable
            </button>
          `}
          <button class="btn btn-danger" onclick="app.removePlugin('${this.escapeHtml(plugin.plugin_id)}')">
            🗑️ Remove
          </button>
        </div>
      </div>
    `).join('');
  },

  async enablePlugin(pluginId) {
    if (!confirm(`Enable plugin "${pluginId}"?`)) {
      return;
    }

    try {
      const response = await fetch(`${API_BASE}/${pluginId}/enable`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json'
        }
      });

      if (!response.ok) {
        const error = await response.json();
        throw new Error(error.message || error.error || 'Failed to enable plugin');
      }

      this.showMessage(`Plugin "${pluginId}" enabled successfully! It may take up to 2 seconds to load.`, 'success');
      
      // Reload plugins after short delay to show updated status
      setTimeout(() => this.loadPlugins(), 500);
    } catch (error) {
      console.error('Error enabling plugin:', error);
      this.showMessage(`Error enabling plugin: ${error.message}`, 'error');
    }
  },

  async disablePlugin(pluginId) {
    if (!confirm(`Disable plugin "${pluginId}"?`)) {
      return;
    }

    try {
      const response = await fetch(`${API_BASE}/${pluginId}/disable`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json'
        }
      });

      if (!response.ok) {
        const error = await response.json();
        throw new Error(error.message || error.error || 'Failed to disable plugin');
      }

      this.showMessage(`Plugin "${pluginId}" disabled successfully! It may take up to 2 seconds to unload.`, 'success');
      
      // Reload plugins after short delay
      setTimeout(() => this.loadPlugins(), 500);
    } catch (error) {
      console.error('Error disabling plugin:', error);
      this.showMessage(`Error disabling plugin: ${error.message}`, 'error');
    }
  },

  async removePlugin(pluginId) {
    if (!confirm(`Delete plugin "${pluginId}"? This cannot be undone.`)) {
      return;
    }

    try {
      const response = await fetch(`${API_BASE}/${pluginId}`, {
        method: 'DELETE'
      });

      if (!response.ok) {
        const error = await response.json();
        throw new Error(error.message || error.error || 'Failed to remove plugin');
      }

      this.showMessage(`Plugin "${pluginId}" removed successfully!`, 'success');
      
      // Reload plugins
      this.loadPlugins();
    } catch (error) {
      console.error('Error removing plugin:', error);
      this.showMessage(`Error removing plugin: ${error.message}`, 'error');
    }
  },

  toggleUploadForm() {
    const uploadForm = document.getElementById('uploadForm');
    uploadForm.classList.toggle('active');
  },

  async handleUpload(event) {
    event.preventDefault();

    const formData = new FormData();
    const pluginFile = document.getElementById('pluginFile').files[0];
    const manifestFile = document.getElementById('manifestFile').files[0];

    if (!pluginFile || !manifestFile) {
      this.showMessage('Please select both plugin binary and manifest files', 'error');
      return;
    }

    formData.append('plugin', pluginFile);
    formData.append('manifest', manifestFile);

    try {
      this.showMessage('Uploading plugin...', 'info');

      const response = await fetch(`${API_BASE}/upload`, {
        method: 'POST',
        body: formData
      });

      if (!response.ok) {
        const error = await response.json();
        throw new Error(error.message || error.error || 'Upload failed');
      }

      const result = await response.json();
      
      this.showMessage(`Plugin "${result.plugin_id}" uploaded successfully!`, 'success');
      
      // Reset form
      event.target.reset();
      this.toggleUploadForm();
      
      // Reload plugins
      this.loadPlugins();
    } catch (error) {
      console.error('Error uploading plugin:', error);
      this.showMessage(`Error uploading plugin: ${error.message}`, 'error');
    }
  },

  showMessage(message, type = 'info') {
    const messageEl = document.getElementById('message');
    const className = type === 'error' ? 'error' : (type === 'success' ? 'success' : 'info');
    
    messageEl.innerHTML = `
      <div class="${className}">
        ${this.escapeHtml(message)}
      </div>
    `;

    // Auto-hide after 5 seconds
    setTimeout(() => {
      messageEl.innerHTML = '';
    }, 5000);
  },

  escapeHtml(text) {
    const div = document.createElement('div');
    div.textContent = text;
    return div.innerHTML;
  }
};

// Initialize app when DOM is ready
if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', () => app.init());
} else {
  app.init();
}
