const fs = require('fs').promises;
const path = require('path');
const crypto = require('crypto');

/**
 * Centralized logging and audit trail for web server operations
 * Logs uploads, plugin lifecycle events, and administrative actions
 */
class Logger {
  constructor(logDir = path.join(__dirname, '..', 'logs')) {
    this.logDir = logDir;
    this.auditFile = path.join(logDir, 'audit.log');
    this.errorFile = path.join(logDir, 'errors.log');
    this.ensureLogDir();
  }

  async ensureLogDir() {
    try {
      await fs.mkdir(this.logDir, { recursive: true });
    } catch (error) {
      console.error('Failed to create log directory:', error);
    }
  }

  /**
   * Format log entry with timestamp and structured data
   */
  formatEntry(level, category, message, metadata = {}) {
    const timestamp = new Date().toISOString();
    const entry = {
      timestamp,
      level,
      category,
      message,
      ...metadata
    };
    return JSON.stringify(entry) + '\n';
  }

  /**
   * Write log entry to file
   */
  async writeLog(filePath, entry) {
    try {
      await fs.appendFile(filePath, entry, 'utf8');
    } catch (error) {
      console.error(`Failed to write log to ${filePath}:`, error);
    }
  }

  /**
   * Log plugin upload event
   * @param {string} pluginId - Plugin identifier
   * @param {string} uploaderIp - IP address of uploader
   * @param {string} filePath - Path to uploaded plugin file
   * @param {Object} manifest - Plugin manifest data
   */
  async logUpload(pluginId, uploaderIp, filePath, manifest) {
    const checksum = await this.calculateChecksum(filePath);
    const entry = this.formatEntry('INFO', 'PLUGIN_UPLOAD', 'Plugin uploaded', {
      plugin_id: pluginId,
      uploader_ip: uploaderIp,
      checksum,
      plugin_name: manifest.plugin_name,
      plugin_version: manifest.plugin_version,
      commands: manifest.commands,
      file_path: filePath
    });
    await this.writeLog(this.auditFile, entry);
  }

  /**
   * Log plugin enable event
   */
  async logEnable(pluginId, operatorIp) {
    const entry = this.formatEntry('INFO', 'PLUGIN_ENABLE', 'Plugin enabled', {
      plugin_id: pluginId,
      operator_ip: operatorIp
    });
    await this.writeLog(this.auditFile, entry);
  }

  /**
   * Log plugin disable event
   */
  async logDisable(pluginId, operatorIp) {
    const entry = this.formatEntry('INFO', 'PLUGIN_DISABLE', 'Plugin disabled', {
      plugin_id: pluginId,
      operator_ip: operatorIp
    });
    await this.writeLog(this.auditFile, entry);
  }

  /**
   * Log plugin removal event
   */
  async logRemove(pluginId, operatorIp) {
    const entry = this.formatEntry('INFO', 'PLUGIN_REMOVE', 'Plugin removed', {
      plugin_id: pluginId,
      operator_ip: operatorIp
    });
    await this.writeLog(this.auditFile, entry);
  }

  /**
   * Log kill-switch toggle
   */
  async logKillSwitch(enabled, operatorIp) {
    const entry = this.formatEntry('WARN', 'KILL_SWITCH', 'Kill switch toggled', {
      enabled,
      operator_ip: operatorIp
    });
    await this.writeLog(this.auditFile, entry);
  }

  /**
   * Log error event
   */
  async logError(category, message, error, metadata = {}) {
    const entry = this.formatEntry('ERROR', category, message, {
      error_message: error.message,
      error_stack: error.stack,
      ...metadata
    });
    await this.writeLog(this.errorFile, entry);
  }

  /**
   * Log authentication failure
   */
  async logAuthFailure(ip, username) {
    const entry = this.formatEntry('WARN', 'AUTH_FAILURE', 'Authentication failed', {
      ip,
      username
    });
    await this.writeLog(this.auditFile, entry);
  }

  /**
   * Calculate SHA-256 checksum of file
   */
  async calculateChecksum(filePath) {
    try {
      const fileBuffer = await fs.readFile(filePath);
      return crypto.createHash('sha256').update(fileBuffer).digest('hex');
    } catch (error) {
      console.error('Failed to calculate checksum:', error);
      return 'unknown';
    }
  }

  /**
   * Query audit logs (for monitoring/debugging)
   * @param {Object} options - Query options (limit, category, level)
   * @returns {Promise<Array>} Array of log entries
   */
  async queryAuditLogs(options = {}) {
    const { limit = 100, category = null, level = null } = options;
    
    try {
      const content = await fs.readFile(this.auditFile, 'utf8');
      const lines = content.trim().split('\n');
      
      let entries = lines
        .filter(line => line.trim())
        .map(line => {
          try {
            return JSON.parse(line);
          } catch {
            return null;
          }
        })
        .filter(entry => entry !== null);

      // Filter by category
      if (category) {
        entries = entries.filter(e => e.category === category);
      }

      // Filter by level
      if (level) {
        entries = entries.filter(e => e.level === level);
      }

      // Return most recent entries
      return entries.slice(-limit).reverse();
    } catch (error) {
      if (error.code === 'ENOENT') {
        return [];
      }
      throw error;
    }
  }
}

// Singleton instance
const logger = new Logger();

module.exports = logger;
