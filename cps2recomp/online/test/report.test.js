// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// POST /v1/report: how a match connected, cleaned to its known words, counted by the stats.

import assert from "node:assert/strict";
import test from "node:test";
import worker, { cleanReport } from "../src/index.js";

test("a report keeps only its known words, and no digits in the router's answer", () => {
  const r = cleanReport({ game: "sf2hf", version: "2.4.0", role: "join", os: "windows", strict: 1, stun: true, forward: "failed",
    forwardWhy: "no answer from 198.51.100.1", relay: "ready", name: "Kevin", address: "198.51.100.2:5000",
    links: [{ way: "relay-here", peer: "internet", told: false, directHeard: true, ms: 3120, address: "x" }] });
  assert.deepEqual(r, { game: "sf2hf", version: "2.4.0", role: "join", os: "windows", strict: 1, stun: true, six: false, forward: "failed",
    forwardWhy: "no answer from ...", relay: "ready", links: [{ way: "relay-here", peer: "internet", told: false, directHeard: true, ms: 3120, offRelayMs: 0 }] });
  assert.equal(cleanReport({ links: [] }), null);
  assert.equal(cleanReport({ links: [{ way: "sideways" }] }).links[0].way, "?");
});

test("the route hands the stats the report with the network's country and owner", async () => {
  const sent = [];
  const env = { STATS: { idFromName: () => "all", get: () => ({ fetch: async (url, init) => { sent.push({ url, body: JSON.parse(init.body) }); return Response.json({}); } }) } };
  const waits = [];
  const request = new Request("https://service/v1/report", { method: "POST", body: JSON.stringify({ game: "ssf2t", role: "host", links: [{ way: "direct", peer: "lan" }] }) });
  Object.defineProperty(request, "cf", { value: { country: "US", asOrganization: "Example Fiber" } });
  const answer = await worker.fetch(request, env, { waitUntil: (p) => waits.push(p) });
  assert.equal(answer.status, 200);
  await Promise.all(waits);
  assert.equal(sent.length, 1);
  assert.equal(sent[0].url, "https://stats/connected");
  assert.equal(sent[0].body.country, "US");
  assert.equal(sent[0].body.network, "Example Fiber");
  assert.equal(sent[0].body.links[0].way, "direct");
});
