#pragma once

// Copy this file to `secrets.h` (which is git-ignored) and fill in your values.
// NEVER put your real Google Gemini API key here. That key belongs only in the
// Cloudflare Worker secret store (GEMINI_API_KEY).

// Full HTTPS URL of your deployed Cloudflare Worker (no trailing slash).
// Example: "https://wisper-gemini-proxy.your-subdomain.workers.dev"
#define WISPER_PROXY_URL "https://wisper-gemini-proxy.REPLACE_ME.workers.dev"

// Separate revocable device bearer token configured as WISPER_DEVICE_TOKEN
// in your Cloudflare Worker secrets.
#define WISPER_DEVICE_TOKEN "REPLACE_WITH_LONG_RANDOM_DEVICE_TOKEN"

// Local Web Dashboard PIN/Token required in the X-Wisper-Pin header for all
// state-changing POST endpoints (/api/ask, /api/alarms, /api/system/reboot, etc.).
// Change this before flashing. Only use the dashboard on a trusted private LAN.
#define WISPER_LOCAL_PIN "CHANGE_ME_LOCAL_PIN"
