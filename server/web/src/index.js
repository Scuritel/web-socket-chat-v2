const express = require('express');
const path = require('path');

const app = express();
app.use(express.json());

// Mount commands route
const commandsRoute = require('./routes/commands');
app.use('/api/commands', commandsRoute);

// Rate limiter middleware for management APIs
const { createLimiter } = require('./rate_limiter');
const managementLimiter = createLimiter({ max: 20 });

// Apply limiter to plugin and admin management routes
app.use('/api/plugins', managementLimiter);
app.use('/api/admin', managementLimiter);

// Mount admin routes (kill-switch, admin controls)
const adminRoute = require('./routes/admin');
app.use('/api/admin', adminRoute);

// Placeholder for other plugin routes (uploads, enable/disable)
// const pluginsRoute = require('./routes/plugins');
// app.use('/api/plugins', pluginsRoute);

// Only start listening when executed directly; this allows tests to `require()` the app
if (require.main === module) {
	const port = process.env.PORT || 3000;
	app.listen(port, () => console.log(`Server web app listening on port ${port}`));
}

module.exports = app;
