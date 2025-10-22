const { expect } = require('chai');
const { validateManifest } = require('../../../server/web/src/plugin_validator');
const path = require('path');
const fs = require('fs');

describe('Manifest validation', () => {
  it('accepts the valid example manifest', () => {
    const p = path.join(__dirname, '..', 'contracts', 'examples', 'echo_manifest_valid.json');
    const content = JSON.parse(fs.readFileSync(p, 'utf8'));
    const res = validateManifest(content);
    expect(res.valid).to.equal(true);
    expect(res.errors).to.be.null;
  });

  it('rejects the invalid example manifest', () => {
    const p = path.join(__dirname, '..', 'contracts', 'examples', 'manifest_invalid_missing_commands.json');
    const content = JSON.parse(fs.readFileSync(p, 'utf8'));
    const res = validateManifest(content);
    expect(res.valid).to.equal(false);
    expect(res.errors).to.be.an('array');
  });
});
