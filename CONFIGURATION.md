# Wisper 2.0.8 Configuration & Secrets Guide

## 1. Cloudflare Worker Secrets (Gemini API Key)
Your Google Gemini API key (`GEMINI_API_KEY`) must **only** be stored as a Cloudflare Worker secret, never in firmware, HTML/JS, or Git:
```bash
cd worker
npm install
npx wrangler deploy
npx wrangler secret put GEMINI_API_KEY
npx wrangler secret put WISPER_DEVICE_TOKEN
```
Verify `GEMINI_MODEL = "gemini-3.5-flash-lite"` is set in `worker/wrangler.toml`.

## 2. Firmware Secrets (`wisper-fw/secrets.h`)
1. Copy `wisper-fw/secrets.example.h` to `wisper-fw/secrets.h`.
2. Set `WISPER_PROXY_URL` to your deployed Worker URL.
3. Set `WISPER_DEVICE_TOKEN` to the exact same token you entered in `wrangler secret put WISPER_DEVICE_TOKEN`.
4. Set `WISPER_LOCAL_PIN` to a private PIN/passcode for the local web dashboard's `POST` endpoints.

## 3. Wi-Fi Credentials (Device-Only)
Browser-based Wi-Fi configuration is intentionally removed. Configure Wi-Fi exclusively on the OLED using the 3-button keyboard (`D6` -> **Wi-Fi Manager** -> **Scan Networks**).

## 4. Trusted Private Network Policy
The ESP8266 web dashboard uses plain HTTP on your local LAN. **Never** port-forward or expose it to the public internet.
