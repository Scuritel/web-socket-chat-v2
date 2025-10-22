const express = require('express');
const fs = require('fs').promises;
const path = require('path');

const router = express.Router();

// Path to the canonical commands registry in the specs folder
const commandsPath = path.join(__dirname, '..', '..', '..', 'specs', '001-websocket-plugin-server', 'contracts', 'commands.json');

// Helper to resolve path relative to repo root if above doesn't match (fallback)
const fallbackPath = path.join(__dirname, '..', '..', '..', '..', 'specs', '001-websocket-plugin-server', 'contracts', 'commands.json');

async function readCommands() {
  try {
    const txt = await fs.readFile(commandsPath, 'utf8');
    return JSON.parse(txt);
  } catch (err) {
    // try fallback
    try {
      const txt = await fs.readFile(fallbackPath, 'utf8');
      return JSON.parse(txt);
    } catch (err2) {
      const e = new Error('commands registry not found');
      e.cause = err2;
      throw e;
    }
  }
}

router.get('/', async (req, res) => {
  try {
    const data = await readCommands();
    // Normalize shape: accept either an array or an object with `commands`.
    let commands = [];
    if (Array.isArray(data)) commands = data;
    else if (data && Array.isArray(data.commands)) commands = data.commands;

    // Ensure each command matches the OpenAPI `Command` schema: provide `name` (fallback to `label`).
    const normalized = commands.map((c) => ({
      // preserve existing fields
      ...c,
      // OpenAPI expects `name` field; older registry uses `label`.
      name: c.name || c.label || c.id,
    }));

    return res.json({ commands: normalized });
  } catch (err) {
    console.error('Failed to load commands registry:', err);
    return res.status(500).json({ error_code: 'commands_registry_unavailable', message: 'Commands registry unavailable', timestamp: new Date().toISOString() });
  }
});

module.exports = router;
