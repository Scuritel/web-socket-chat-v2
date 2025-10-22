const request = require('supertest');
const { expect } = require('chai');
const app = require('../src/index');

describe('Admin kill-switch API', () => {
  it('reads default kill-switch state (false)', async () => {
    const res = await request(app).get('/api/admin/kill-switch');
    expect(res.status).to.equal(200);
    expect(res.body).to.have.property('disabled');
    expect(res.body.disabled).to.equal(false);
  });

  it('toggles kill-switch', async () => {
    const res1 = await request(app).post('/api/admin/kill-switch/toggle');
    expect(res1.status).to.equal(200);
    expect(res1.body.disabled).to.equal(true);

    const res2 = await request(app).post('/api/admin/kill-switch/toggle');
    expect(res2.status).to.equal(200);
    expect(res2.body.disabled).to.equal(false);
  });

  it('sets kill-switch explicitly', async () => {
    const res = await request(app).post('/api/admin/kill-switch/set').send({ disabled: true });
    expect(res.status).to.equal(200);
    expect(res.body.disabled).to.equal(true);
  });
});
