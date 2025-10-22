const rateLimit = require('express-rate-limit');

// Simple rate limiter: 10 requests per minute per IP by default
function createLimiter(options = {}) {
  const opts = Object.assign({
    windowMs: 60 * 1000, // 1 minute
    max: 10,
    standardHeaders: true,
    legacyHeaders: false,
    message: { error: 'too_many_requests', message: 'Rate limit exceeded' },
  }, options);

  return rateLimit(opts);
}

module.exports = { createLimiter };
