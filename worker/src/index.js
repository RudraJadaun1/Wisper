const MAX_QUESTION_LEN = 240;
const MAX_ANSWER_LEN = 600;
const RATE_WINDOW_MS = 60_000;
const RATE_MAX_REQ = 12;

const recentHits = [];

function jsonResp(obj, status = 200) {
  return new Response(JSON.stringify(obj), {
    status,
    headers: { "Content-Type": "application/json", "Cache-Control": "no-store" }
  });
}

function timingSafeEqual(a, b) {
  if (typeof a !== "string" || typeof b !== "string" || a.length !== b.length) return false;
  let diff = 0;
  for (let i = 0; i < a.length; i++) diff |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return diff === 0;
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (request.method !== "POST" || url.pathname !== "/ask") {
      return jsonResp({ error: "Not found" }, 404);
    }

    if (!env.GEMINI_API_KEY) {
      return jsonResp({ error: "GEMINI_API_KEY secret missing" }, 500);
    }
    if (!env.WISPER_DEVICE_TOKEN) {
      return jsonResp({ error: "WISPER_DEVICE_TOKEN secret missing" }, 500);
    }

    const auth = request.headers.get("Authorization") || "";
    const token = auth.startsWith("Bearer ") ? auth.slice(7).trim() : "";
    if (!timingSafeEqual(token, env.WISPER_DEVICE_TOKEN)) {
      return jsonResp({ error: "Unauthorized device token" }, 401);
    }

    const now = Date.now();
    while (recentHits.length && now - recentHits[0] > RATE_WINDOW_MS) recentHits.shift();
    if (recentHits.length >= RATE_MAX_REQ) {
      return jsonResp({ error: "Rate limit exceeded" }, 429);
    }
    recentHits.push(now);

    let body;
    try {
      body = await request.json();
    } catch {
      return jsonResp({ error: "Invalid JSON" }, 400);
    }

    const question = typeof body?.question === "string" ? body.question.trim() : "";
    if (!question || question.length > MAX_QUESTION_LEN) {
      return jsonResp({ error: "Question must be 1..240 chars" }, 400);
    }

    const model = (env.GEMINI_MODEL || "gemini-3.5-flash-lite").trim();
    const apiUrl = `https://generativelanguage.googleapis.com/v1beta/models/${encodeURIComponent(model)}:generateContent`;

    const payload = {
      systemInstruction: {
        parts: [{ text: "Answer concisely in plain text under 90 words for a tiny 128x64 OLED screen. No markdown formatting." }]
      },
      contents: [{ role: "user", parts: [{ text: question }] }],
      generationConfig: { maxOutputTokens: 180, temperature: 0.4 }
    };

    let upstream;
    try {
      upstream = await fetch(apiUrl, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "x-goog-api-key": env.GEMINI_API_KEY
        },
        body: JSON.stringify(payload)
      });
    } catch {
      return jsonResp({ error: "Gemini API unavailable" }, 502);
    }

    if (!upstream.ok) {
      if (upstream.status === 401 || upstream.status === 403) {
        return jsonResp({ error: "Gemini API key invalid or unauthorized" }, 502);
      }
      if (upstream.status === 404) {
        return jsonResp({ error: "Gemini model not found" }, 502);
      }
      if (upstream.status === 429) {
        return jsonResp({ error: "Gemini rate limit exceeded" }, 429);
      }
      return jsonResp({ error: `Gemini API error (HTTP ${upstream.status})` }, 502);
    }

    let data;
    try {
      data = await upstream.json();
    } catch {
      return jsonResp({ error: "Malformed Gemini response" }, 502);
    }

    const cand = data?.candidates?.[0];
    if (!cand) {
      const reason = data?.promptFeedback?.blockReason || "Blocked or empty";
      return jsonResp({ error: `Response blocked (${reason})` }, 422);
    }
    if (cand.finishReason === "SAFETY") {
      return jsonResp({ error: "Blocked by safety filter" }, 422);
    }

    let answer = (cand.content?.parts || []).map(p => p.text || "").join(" ").trim();
    if (!answer) {
      return jsonResp({ error: "Empty answer" }, 502);
    }
    if (answer.length > MAX_ANSWER_LEN) {
      answer = answer.slice(0, MAX_ANSWER_LEN - 3) + "...";
    }

    return jsonResp({ answer }, 200);
  }
};
