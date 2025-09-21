// Example configuration for Discord webhooks
// Copy this file to config.js and fill in your actual webhook URLs

module.exports = {
  // Webhook 1: Auto mode notifications
  // - Mode change from manual to auto
  // - Relay state changes in auto mode
  // - Fertilizer state (combined fertA + fertB)
  DISCORD_WEBHOOK_AUTO: "https://discord.com/api/webhooks/YOUR_WEBHOOK_ID_1/YOUR_WEBHOOK_TOKEN_1",
  
  // Webhook 2: Manual mode notifications
  // - Mode change from auto to manual
  // - Relay state changes in manual mode
  // - Separate fertA and fertB notifications
  DISCORD_WEBHOOK_MANUAL: "https://discord.com/api/webhooks/YOUR_WEBHOOK_ID_2/YOUR_WEBHOOK_TOKEN_2",
  
  // Webhook 3: Sensor notifications (any mode)
  // - Sensor values at specified notification time
  DISCORD_WEBHOOK_SENSOR: "https://discord.com/api/webhooks/YOUR_WEBHOOK_ID_3/YOUR_WEBHOOK_TOKEN_3"
};

// To set these in Firebase, use:
// firebase functions:config:set discord.webhook_auto="YOUR_WEBHOOK_URL_1"
// firebase functions:config:set discord.webhook_manual="YOUR_WEBHOOK_URL_2"
// firebase functions:config:set discord.webhook_sensor="YOUR_WEBHOOK_URL_3"
