// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// The waiting room's countries: a chosen one is passed on to the others; none, or anything not two letters, is not.

import assert from "node:assert/strict";
import test from "node:test";
import { Room } from "../src/index.js";

test("a chosen country is passed on, in capitals; none or a bad one is not", async () => {
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const here = async (secret, more) => (await room.fetch(new Request("https://room/here", { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3"], protocol: 10, version: "v", ...more }) }))).json();
  await here("a", { country: "fr" });
  let seen = await here("b", {});
  assert.equal(seen.players[0].country, "FR");
  seen = await here("a", {});
  assert.equal(seen.players[0].country, undefined);
  for (const country of ["FRA", "1x", "<b", 7, null]) {
    await here("b", { country });
    assert.equal((await here("a", {})).players[0].country, undefined, JSON.stringify(country));
  }
});

test("one lost check-in from a launcher in the background doesn't hide its player; one gone is let go", async (t) => {
  t.mock.timers.enable({ apis: ["Date"], now: 1e12 });
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const here = async (secret) => (await room.fetch(new Request("https://room/here", { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3"], protocol: 10, version: "v" }) }))).json();
  await here("b");
  t.mock.timers.tick(28 * 1000); // (10 seconds, 8 without an answer, 10 more)
  assert.deepEqual((await here("a")).players.map((p) => p.name), ["b"]);
  t.mock.timers.tick(3 * 1000);
  assert.deepEqual((await here("a")).players, []);
});

test("players on another version are told apart, with it; one who blocked or takes no invitations is not", async () => {
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const here = async (secret, more) => (await room.fetch(new Request("https://room/here", { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3"], protocol: 10, version: "2.2.0", ...more }) }))).json();
  const me = await here("a", {});
  await here("b", {});
  await here("c", { version: "2.1.0", protocol: 9 });
  await here("d", { version: "2.1.0", invitable: false });
  await here("e", { version: "2.1.0", blocked: [me.id] });
  const seen = await here("a", {});
  assert.deepEqual(seen.players.map((p) => [p.name, p.version]), [["b", "2.2.0"]]);
  assert.deepEqual(seen.others.map((p) => [p.name, p.version]), [["c", "2.1.0"]]);
});
