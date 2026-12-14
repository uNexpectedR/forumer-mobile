// Checks what the phone's network layer can do against logos.dev, from a
// computer, with the same js-waku setup as src/lib/forumer/network.ts:
// which store nodes connect, which protocols they offer, whether store,
// light push and filter work for Forumer's topics.
//
//   node scripts/probe-logos-dev.mjs [pf-<16 hex id> ...]
//
// It sends one message to /forumer/3/probe/proto, a topic no Forumer reads.

import { readFileSync } from "node:fs";
import { noise, pureJsCrypto } from "@chainsafe/libp2p-noise";
import { tcp } from "@libp2p/tcp";
import { multiaddr } from "@multiformats/multiaddr";
import { Protocols, createDecoder, createEncoder, createLightNode, waitForRemotePeer } from "@waku/sdk";
import { createRoutingInfo } from "@waku/utils";

const NETWORK = { clusterId: 3, numShardsInCluster: 8 };
const source = readFileSync(new URL("../src/lib/forumer/network.ts", import.meta.url), "utf8");
const PEERS = [...source.matchAll(/"(\/dns4\/[^"]+\/p2p\/[^"]+)"/g)].map((m) => m[1]);
const topics = ["/forumer/3/public/proto", ...process.argv.slice(2).map((id) => `/forumer/3/${id.replace(/^\/?/, "").replace(/^(?!pf-)/, "pf-")}/proto`)];

const t0 = Date.now();
const log = (...args) => console.log(`[${((Date.now() - t0) / 1000).toFixed(1).padStart(5)}s]`, ...args);
const withTimeout = (p, ms, what) => Promise.race([p, new Promise((_, no) => setTimeout(() => no(new Error(`${what}: no answer in ${ms / 1000}s`)), ms))]);

log(`js-waku light node, cluster 3, ${PEERS.length} store nodes from network.ts`);
const node = await createLightNode({
  defaultBootstrap: false,
  bootstrapPeers: PEERS,
  store: { peers: PEERS },
  networkConfig: NETWORK,
  discovery: { dns: false, peerExchange: false, peerCache: false },
  libp2p: { transports: [tcp()], connectionEncrypters: [noise({ crypto: pureJsCrypto })] },
});
await node.start();

// 1. Dial each node and list what it offers.
for (const addr of PEERS) {
  const name = addr.split("/")[2];
  try {
    const conn = await withTimeout(node.libp2p.dial(multiaddr(addr)), 15_000, "dial");
    await new Promise((r) => setTimeout(r, 1500)); // let identify finish
    const peer = await node.libp2p.peerStore.get(conn.remotePeer);
    const waku = peer.protocols.filter((p) => p.startsWith("/vac/waku")).sort();
    log(`OK   ${name}`);
    log(`     ${waku.join("  ") || "(no waku protocols reported)"}`);
  } catch (error) {
    log(`FAIL ${name}: ${error?.message ?? error}`);
  }
}
log("connected peers:", (await node.getConnectedPeers()).length);

for (const [label, proto] of [["store", Protocols.Store], ["light push", Protocols.LightPush], ["filter", Protocols.Filter]]) {
  try {
    await waitForRemotePeer(node, [proto], 8_000);
    log(`${label}: a peer is ready`);
  } catch (error) {
    log(`${label}: NO peer ready (${error?.message ?? error})`);
  }
}

// 2. Store history for each topic, per node.
const peers = await node.getConnectedPeers();
for (const topic of topics) {
  const decoder = createDecoder(topic, createRoutingInfo(NETWORK, { contentTopic: topic }));
  log(`store ${topic} (pubsub ${decoder.pubsubTopic})`);
  for (const peer of peers.slice(0, 6)) {
    let messages = 0;
    try {
      await withTimeout(
        (async () => {
          for await (const page of node.store.queryGenerator([decoder], {
            timeStart: new Date(Date.now() - 24 * 3600_000 + 60_000),
            paginationForward: false,
            paginationLimit: 100,
            peerId: peer.id,
          })) {
            messages += (await Promise.all(page)).filter((m) => m?.payload).length;
            if (messages >= 100) break;
          }
        })(),
        15_000,
        "store",
      );
      log(`     ${peer.id.toString().slice(-8)}: ${messages} messages in the last day`);
    } catch (error) {
      log(`     ${peer.id.toString().slice(-8)}: FAIL ${error?.message ?? error} (${messages} so far)`);
    }
  }
}

// 3. Light push to a topic no Forumer reads.
const probeTopic = "/forumer/3/probe/proto";
const encoder = createEncoder({ contentTopic: probeTopic, routingInfo: createRoutingInfo(NETWORK, { contentTopic: probeTopic }), ephemeral: false });
try {
  const result = await withTimeout(node.lightPush.send(encoder, { payload: new TextEncoder().encode(`forumer probe ${new Date().toISOString()}`) }), 20_000, "light push");
  log(`light push: ${result.successes.length} accepted, ${result.failures.length} failed`);
  for (const f of result.failures) log(`     failed: ${f.error}${f.peerId ? " at " + f.peerId.toString().slice(-8) : ""}`);
} catch (error) {
  log(`light push: FAIL ${error?.message ?? error}`);
}

// 4. Filter: subscribe to the public topic for 20 s.
try {
  const decoder = createDecoder(topics[0], createRoutingInfo(NETWORK, { contentTopic: topics[0] }));
  let seen = 0;
  const ok = await withTimeout(node.filter.subscribe(decoder, () => { seen += 1; }), 15_000, "filter subscribe");
  log(`filter subscribe: ${ok ? "ok" : "refused"}; listening 20 s for public-topic traffic...`);
  await new Promise((r) => setTimeout(r, 20_000));
  log(`filter: ${seen} messages arrived`);
} catch (error) {
  log(`filter: FAIL ${error?.message ?? error}`);
}

await node.stop();
process.exit(0);
