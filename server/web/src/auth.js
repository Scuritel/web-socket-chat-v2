// Basic HTTP Basic Auth middleware for management UI
// Configuration via environment variables

const basicAuth = require('express').basicAuth || null;

// Simple auth middleware using Basic Auth
// In production, use proper auth (OAuth, JWT, etc.)
function createAuthMiddleware() {
  const username = process.env.ADMIN_USERNAME || 'admin';
  const password = process.env.ADMIN_PASSWORD || 'changeme';

  if (!basicAuth) {
    // Fallback simple implementation if express-basic-auth not available
    return (req, res, next) => {
      const authHeader = req.headers.authorization;
      
      if (!authHeader || !authHeader.startsWith('Basic ')) {
        res.setHeader('WWW-Authenticate', 'Basic realm="Management UI"');
        return res.status(401).json({ error: 'Authentication required' });
      }

      const base64Credentials = authHeader.slice(6);
      const credentials = Buffer.from(base64Credentials, 'base64').toString('utf-8');
      const [user, pass] = credentials.split(':');

      if (user === username && pass === password) {
        return next();
      }

      res.setHeader('WWW-Authenticate', 'Basic realm="Management UI"');
      return res.status(401).json({ error: 'Invalid credentials' });
    };
  }

  return basicAuth({
    users: { [username]: password },
    challenge: true,
    realm: 'Management UI'
  });
}

module.exports = { createAuthMiddleware };
