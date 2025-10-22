const request = require('supertest');
const { expect } = require('chai');
const path = require('path');
const fs = require('fs');

const app = require('../src/index');

describe('Kill-switch persistence', () => {
  const stateFile = path.join(__dirname, '..', 'data', 'kill_switch.json');

  after(() => {
    // cleanup state file
    try { fs.unlinkSync(stateFile); } catch (e) {}
  });

  it('persists state to disk when set', async () => {
    const res = await request(app).post('/api/admin/kill-switch/set').send({ disabled: true });
    expect(res.status).to.equal(200);
    expect(res.body.disabled).to.equal(true);

    const txt = fs.readFileSync(stateFile, 'utf8');
    const obj = JSON.parse(txt);
    expect(obj.disabled).to.equal(true);
  });
});
