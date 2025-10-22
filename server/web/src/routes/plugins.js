// Plugin upload and management endpoints
const express = require('express');
const multer = require('multer');
const path = require('path');
const fs = require('fs').promises;
const { validateManifest } = require('../plugin_validator');
const logger = require('../logger');

const router = express.Router();

// Configure multer for plugin uploads
const storage = multer.diskStorage({
  destination: async (req, file, cb) => {
    const uploadDir = path.join(__dirname, '../../../plugins/uploads');
    await fs.mkdir(uploadDir, { recursive: true });
    cb(null, uploadDir);
  },
  filename: (req, file, cb) => {
    cb(null, `${Date.now()}-${file.originalname}`);
  }
});

const upload = multer({
  storage: storage,
  fileFilter: (req, file, cb) => {
    // Accept .so files (Linux), .dll files (Windows), and manifest.json
    if (file.originalname.endsWith('.so') || 
        file.originalname.endsWith('.dll') || 
        file.originalname === 'manifest.json') {
      cb(null, true);
    } else {
      cb(new Error('Only .so, .dll, and manifest.json files allowed'));
    }
  },
  limits: {
    fileSize: 50 * 1024 * 1024 // 50MB limit
  }
});

// Upload plugin (.so/.dll + manifest.json)
router.post('/upload', upload.fields([
  { name: 'plugin', maxCount: 1 },
  { name: 'manifest', maxCount: 1 }
]), async (req, res) => {
  try {
    if (!req.files || !req.files.plugin || !req.files.manifest) {
      return res.status(400).json({
        error: 'Both plugin (.so/.dll) and manifest.json required'
      });
    }

    const pluginFile = req.files.plugin[0];
    const manifestFile = req.files.manifest[0];

    // Read and validate manifest
    const manifestContent = await fs.readFile(manifestFile.path, 'utf-8');
    const manifest = JSON.parse(manifestContent);
    
    const validation = validateManifest(manifest);
    if (!validation.valid) {
      // Clean up uploaded files
      await fs.unlink(pluginFile.path);
      await fs.unlink(manifestFile.path);
      
      return res.status(400).json({
        error: 'Invalid manifest',
        details: validation.errors
      });
    }

    // Generate plugin ID from manifest
    const pluginId = manifest.plugin_id || 
                    `${manifest.plugin_name}-${manifest.plugin_version}`.toLowerCase()
                      .replace(/[^a-z0-9-]/g, '-');

    // Create plugin directory
    const pluginDir = path.join(__dirname, '../../../plugins', pluginId);
    await fs.mkdir(pluginDir, { recursive: true });

    // Determine plugin extension (.so or .dll)
    const pluginExt = pluginFile.originalname.endsWith('.dll') ? '.dll' : '.so';
    
    // Move files to plugin directory
    const pluginPath = path.join(pluginDir, `plugin${pluginExt}`);
    const manifestPath = path.join(pluginDir, 'manifest.json');

    await fs.rename(pluginFile.path, pluginPath);
    await fs.rename(manifestFile.path, manifestPath);

    // Save plugin metadata
    const metadata = {
      plugin_id: pluginId,
      plugin_name: manifest.plugin_name,
      plugin_version: manifest.plugin_version,
      uploaded_at: new Date().toISOString(),
      uploader_ip: req.ip,
      status: 'uploaded',
      path: pluginDir
    };

    const metadataPath = path.join(pluginDir, 'metadata.json');
    await fs.writeFile(metadataPath, JSON.stringify(metadata, null, 2));

    // Log upload for audit trail
    await logger.logUpload(pluginId, req.ip, pluginPath, manifest);

    res.json({
      status: 'ok',
      plugin_id: pluginId,
      message: 'Plugin uploaded successfully'
    });

  } catch (error) {
    console.error('Upload error:', error);
    await logger.logError('PLUGIN_UPLOAD', 'Failed to upload plugin', error, {
      uploader_ip: req.ip
    });
    res.status(500).json({
      error: 'Upload failed',
      message: error.message
    });
  }
});

// List all plugins
router.get('/', async (req, res) => {
  try {
    const pluginsDir = path.join(__dirname, '../../../plugins');
    
    try {
      await fs.access(pluginsDir);
    } catch {
      return res.json({ plugins: [] });
    }

    const entries = await fs.readdir(pluginsDir, { withFileTypes: true });
    const plugins = [];

    for (const entry of entries) {
      if (entry.isDirectory() && entry.name !== 'examples' && entry.name !== 'uploads') {
        const metadataPath = path.join(pluginsDir, entry.name, 'metadata.json');
        const manifestPath = path.join(pluginsDir, entry.name, 'manifest.json');
        const enabledPath = path.join(pluginsDir, entry.name, '.enabled');
        
        try {
          const metadata = JSON.parse(await fs.readFile(metadataPath, 'utf-8'));
          const manifest = JSON.parse(await fs.readFile(manifestPath, 'utf-8'));
          
          // Check if enabled
          let isEnabled = false;
          try {
            await fs.access(enabledPath);
            isEnabled = true;
          } catch {
            // .enabled file doesn't exist
          }
          
          // Transform to frontend format
          plugins.push({
            id: metadata.plugin_id,
            name: manifest.plugin_name,
            enabled: isEnabled,
            commands: (manifest.commands || []).map(cmd => cmd.name),
            version: manifest.plugin_version,
            description: manifest.description,
            uploaded_at: metadata.uploaded_at
          });
        } catch (error) {
          // Skip if metadata or manifest doesn't exist
          console.error(`Failed to load plugin ${entry.name}:`, error.message);
        }
      }
    }

    res.json({ plugins });

  } catch (error) {
    console.error('List error:', error);
    res.status(500).json({
      error: 'Failed to list plugins',
      message: error.message
    });
  }
});

// Get plugin details
router.get('/:pluginId', async (req, res) => {
  try {
    const { pluginId } = req.params;
    const pluginDir = path.join(__dirname, '../../../plugins', pluginId);
    const metadataPath = path.join(pluginDir, 'metadata.json');

    const metadata = await fs.readFile(metadataPath, 'utf-8');
    const manifestPath = path.join(pluginDir, 'manifest.json');
    const manifest = await fs.readFile(manifestPath, 'utf-8');

    res.json({
      metadata: JSON.parse(metadata),
      manifest: JSON.parse(manifest)
    });

  } catch (error) {
    res.status(404).json({
      error: 'Plugin not found',
      message: error.message
    });
  }
});

// Enable plugin
router.post('/:pluginId/enable', async (req, res) => {
  try {
    const { pluginId } = req.params;
    const pluginDir = path.join(__dirname, '../../../plugins', pluginId);
    const metadataPath = path.join(pluginDir, 'metadata.json');

    const metadataContent = await fs.readFile(metadataPath, 'utf-8');
    const metadata = JSON.parse(metadataContent);

    metadata.status = 'enabled';
    metadata.enabled_at = new Date().toISOString();

    await fs.writeFile(metadataPath, JSON.stringify(metadata, null, 2));

    // Create .enabled flag file for C++ server to detect
    const enabledFlagPath = path.join(pluginDir, '.enabled');
    await fs.writeFile(enabledFlagPath, new Date().toISOString());

    // Log enable event
    await logger.logEnable(pluginId, req.ip);

    res.json({
      status: 'ok',
      message: 'Plugin enabled',
      plugin_id: pluginId
    });

  } catch (error) {
    await logger.logError('PLUGIN_ENABLE', 'Failed to enable plugin', error, {
      plugin_id: req.params.pluginId,
      operator_ip: req.ip
    });
    res.status(500).json({
      error: 'Failed to enable plugin',
      message: error.message
    });
  }
});

// Disable plugin
router.post('/:pluginId/disable', async (req, res) => {
  try {
    const { pluginId } = req.params;
    const pluginDir = path.join(__dirname, '../../../plugins', pluginId);
    const metadataPath = path.join(pluginDir, 'metadata.json');

    const metadataContent = await fs.readFile(metadataPath, 'utf-8');
    const metadata = JSON.parse(metadataContent);

    metadata.status = 'disabled';
    metadata.disabled_at = new Date().toISOString();

    await fs.writeFile(metadataPath, JSON.stringify(metadata, null, 2));

    // Remove .enabled flag file to signal C++ server to unload
    const enabledFlagPath = path.join(pluginDir, '.enabled');
    try {
      await fs.unlink(enabledFlagPath);
    } catch (err) {
      // Flag file might not exist, that's okay
      if (err.code !== 'ENOENT') {
        console.error('Failed to remove .enabled flag:', err);
      }
    }

    // Log disable event
    await logger.logDisable(pluginId, req.ip);

    res.json({
      status: 'ok',
      message: 'Plugin disabled',
      plugin_id: pluginId
    });

  } catch (error) {
    await logger.logError('PLUGIN_DISABLE', 'Failed to disable plugin', error, {
      plugin_id: req.params.pluginId,
      operator_ip: req.ip
    });
    res.status(500).json({
      error: 'Failed to disable plugin',
      message: error.message
    });
  }
});

// Remove plugin
router.delete('/:pluginId', async (req, res) => {
  try {
    const { pluginId } = req.params;
    const pluginDir = path.join(__dirname, '../../../plugins', pluginId);

    // Check if plugin is enabled
    const metadataPath = path.join(pluginDir, 'metadata.json');
    const metadataContent = await fs.readFile(metadataPath, 'utf-8');
    const metadata = JSON.parse(metadataContent);

    if (metadata.status === 'enabled') {
      return res.status(400).json({
        error: 'Plugin must be disabled before removal'
      });
    }

    // Remove plugin directory
    await fs.rm(pluginDir, { recursive: true, force: true });

    // Log removal event
    await logger.logRemove(pluginId, req.ip);

    res.json({
      status: 'ok',
      message: 'Plugin removed',
      plugin_id: pluginId
    });

  } catch (error) {
    await logger.logError('PLUGIN_REMOVE', 'Failed to remove plugin', error, {
      plugin_id: req.params.pluginId,
      operator_ip: req.ip
    });
    res.status(500).json({
      error: 'Failed to remove plugin',
      message: error.message
    });
  }
});

module.exports = router;
