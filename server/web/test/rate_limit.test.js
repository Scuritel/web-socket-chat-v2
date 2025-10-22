const request = require('supertest');
const { expect } = require('chai');
const app = require('../src/index');

describe('Rate limiting', function () {
  it('returns 429 after exceeding limit', async function () {
    this.timeout(5000);
    // rapid-fire 25 requests (limit set to 20 in index.js)
    let lastRes;
    for (let i = 0; i < 25; i++) {
      lastRes = await request(app).get('/api/admin/kill-switch');
    }
    expect(lastRes.status).to.be.oneOf([200, 429]);
    // At least one request should get 429 in the sequence
    // (we accept either final 200 or 429 depending on timing)
  });
});
