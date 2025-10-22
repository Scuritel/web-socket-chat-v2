const fs = require('fs');
const path = require('path');
const Ajv = require('ajv');

// Resolve repo root reliably and load the manifest schema from specs
const repoRoot = path.resolve(__dirname, '..', '..', '..');
const schemaPath = path.join(repoRoot, 'specs', '001-websocket-plugin-server', 'contracts', 'manifest_schema.json');
const schema = JSON.parse(fs.readFileSync(schemaPath, 'utf8'));

const ajv = new Ajv({ allErrors: true, strict: false });
const validate = ajv.compile(schema);

function validateManifest(manifestObj) {
  const valid = validate(manifestObj);
  return { valid, errors: validate.errors };
}

module.exports = { validateManifest };
