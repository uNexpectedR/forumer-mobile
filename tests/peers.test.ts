import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";

// MainActivity resolves the store nodes' names and hands Node the addresses
// (peers.json), so its list wins on the phone. Both must name the same nodes.
test("the Android shell and the network layer list the same logos.dev store nodes", () => {
  const peer = /"(\/dns4\/[^"]+\/p2p\/[^"]+)"/g;
  const ts = [...readFileSync("src/lib/forumer/network.ts", "utf8").matchAll(peer)].map((m) => m[1]);
  const java = [...readFileSync("android/app/src/main/java/com/bristinborah/forumer/MainActivity.java", "utf8").matchAll(peer)].map((m) => m[1]);
  assert.equal(ts.length, 6);
  assert.deepEqual(java, ts);
});
