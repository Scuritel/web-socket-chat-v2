const request = require('supertest');
const { expect } = require('chai');
const path = require('path');

const app = require('../src/index');

describe('GET /api/commands', () => {
  it('returns commands list with expected shape', async () => {
    const res = await request(app).get('/api/commands');
    expect(res.status).to.equal(200);
    expect(res.body).to.be.an('object');
    expect(res.body).to.have.property('commands');
    expect(res.body.commands).to.be.an('array');
    // If non-empty, ensure each command has name and description
    if (res.body.commands.length > 0) {
      const cmd = res.body.commands[0];
      expect(cmd).to.have.property('name');
      expect(cmd).to.have.property('description');
    }
  });
});
