const express = require('express');
const router = express.Router();
const fs = require('fs');
const path = require('path');
const logger = require('../logger');

// Resolve repo root and data file path
const repoRoot = path.resolve(__dirname, '..', '..', '..', '..');
const dataDir = path.join(repoRoot, 'server', 'web', 'data');
const stateFile = path.join(dataDir, 'kill_switch.json');

// Ensure directory exists
function ensureDataDir() {
  try {
    fs.mkdirSync(dataDir, { recursive: true });
  } catch (err) {
    // ignore
  }
}

// Load initial state from disk if present
let killSwitch = false;
try {
  const txt = fs.readFileSync(stateFile, 'utf8');
  const obj = JSON.parse(txt);
  if (typeof obj.disabled === 'boolean') killSwitch = obj.disabled;
} catch (err) {
  // File doesn't exist or parse error: default to false
  killSwitch = false;
}

function persistState() {
  ensureDataDir();
  try {
    fs.writeFileSync(stateFile, JSON.stringify({ disabled: killSwitch }, null, 2), 'utf8');
  } catch (err) {
    console.error('Failed to persist kill-switch state:', err);
  }
}

router.get('/kill-switch', (req, res) => {
  res.json({ disabled: killSwitch });
});

router.post('/kill-switch/toggle', async (req, res) => {
  killSwitch = !killSwitch;
  persistState();
  await logger.logKillSwitch(killSwitch, req.ip);
  res.json({ disabled: killSwitch });
});

router.post('/kill-switch/set', async (req, res) => {
  const { disabled } = req.body;
  if (typeof disabled !== 'boolean') return res.status(400).json({ error: 'disabled must be boolean' });
  killSwitch = disabled;
  persistState();
  await logger.logKillSwitch(killSwitch, req.ip);
  res.json({ disabled: killSwitch });
});

module.exports = router;
