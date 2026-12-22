import { generateKeyPairSync } from "crypto";
import { mkdtempSync, writeFileSync, readFileSync, rmSync } from "fs";
import { tmpdir } from "os";
import { join } from "path";

const dir = mkdtempSync(join(tmpdir(), "board-test-"));
const { privateKey } = generateKeyPairSync("ec", { namedCurve: "prime256v1" });
writeFileSync(join(dir, "key.p8"), privateKey.export({ type: "pkcs8", format: "pem" }));
writeFileSync(join(dir, "asc.json"), JSON.stringify({ keyId: "TEST", issuerId: "00000000-0000-0000-0000-000000000000", key: join(dir, "key.p8") }));

const listing = JSON.parse(readFileSync(new URL("../ios/store/listing.json", import.meta.url), "utf8"));
const storeLocales = Object.keys(listing.locales);
const refused = new Set(["ur-PK"]);
const world = { capabilities: [], detail: null, tables: [], versions: [], locales: [], links: [], calls: [] };
let serial = 0;
const next = kind => `${kind}-${++serial}`;
const releases = [
  { type: "appStoreVersions", id: "ios-1", attributes: { platform: "IOS", versionString: "3.0", appVersionState: "PREPARE_FOR_SUBMISSION" } },
  { type: "appStoreVersions", id: "ios-0", attributes: { platform: "IOS", versionString: "2.9", appVersionState: "READY_FOR_SALE" } },
  { type: "appStoreVersions", id: "mac-1", attributes: { platform: "MAC_OS", versionString: "3.0", appVersionState: "PREPARE_FOR_SUBMISSION" } },
];
const reply = (body, status = 200) => new Response(JSON.stringify(body), { status, headers: { "Content-Type": "application/json" } });
const missing = () => reply({ errors: [{ status: "404" }] }, 404);

const server = Bun.serve({
  port: 0,
  async fetch(request) {
    const url = new URL(request.url);
    const path = url.pathname;
    const body = request.method === "GET" ? null : await request.json();
    world.calls.push(`${request.method} ${path}`);
    if (!request.headers.get("authorization")?.startsWith("Bearer ")) return reply({}, 401);
    if (request.method === "GET" && path === "/v1/bundleIds") return reply({ data: [{ type: "bundleIds", id: "bundle-1", attributes: { identifier: url.searchParams.get("filter[identifier]") } }] });
    if (request.method === "GET" && path === "/v1/bundleIds/bundle-1/bundleIdCapabilities") return reply({ data: world.capabilities.map(c => ({ type: "bundleIdCapabilities", id: c, attributes: { capabilityType: c } })) });
    if (request.method === "POST" && path === "/v1/bundleIdCapabilities") { world.capabilities.push(body.data.attributes.capabilityType); return reply({ data: { type: "bundleIdCapabilities", id: "cap", attributes: body.data.attributes } }, 201); }
    if (request.method === "GET" && path === "/v1/apps") return reply({ data: [{ type: "apps", id: "app-1" }] });
    if (request.method === "GET" && path === "/v1/apps/app-1/appStoreVersions") return reply({ data: releases.filter(v => v.attributes.platform === url.searchParams.get("filter[platform]")) });
    if (request.method === "GET" && path === "/v1/apps/app-1/gameCenterDetail") return world.detail ? reply({ data: world.detail }) : missing();
    if (request.method === "POST" && path === "/v1/gameCenterDetails") { world.detail = { type: "gameCenterDetails", id: "detail-1" }; return reply({ data: world.detail }, 201); }
    if (request.method === "GET" && path === "/v1/gameCenterDetails/detail-1/gameCenterLeaderboardsV2") return reply({ data: world.tables });
    if (request.method === "POST" && path === "/v2/gameCenterLeaderboards") {
      const table = { type: "gameCenterLeaderboards", id: next("table"), attributes: body.data.attributes };
      world.tables.push(table);
      world.versions.push({ type: "gameCenterLeaderboardVersions", id: next("version"), table: table.id, attributes: { version: 1, state: "PREPARE_FOR_SUBMISSION" } });
      return reply({ data: table }, 201);
    }
    let match = path.match(/^\/v2\/gameCenterLeaderboards\/([^/]+)\/versions$/);
    if (request.method === "GET" && match) return reply({ data: world.versions.filter(v => v.table === match[1]) });
    match = path.match(/^\/v2\/gameCenterLeaderboardVersions\/([^/]+)\/localizations$/);
    if (request.method === "GET" && match) return reply({ data: world.locales.filter(l => l.version === match[1]) });
    if (request.method === "POST" && path === "/v2/gameCenterLeaderboardLocalizations") {
      if (refused.has(body.data.attributes.locale)) return reply({ errors: [{ status: "409", code: "ENTITY_ERROR.ATTRIBUTE.INVALID" }] }, 409);
      world.locales.push({ type: "gameCenterLeaderboardLocalizations", id: next("locale"), version: body.data.relationships.version.data.id, attributes: body.data.attributes });
      return reply({ data: world.locales.at(-1) }, 201);
    }
    match = path.match(/^\/v1\/appStoreVersions\/([^/]+)\/gameCenterAppVersion$/);
    if (request.method === "GET" && match) { const link = world.links.find(l => l.release === match[1]); return link ? reply({ data: link }) : missing(); }
    if (request.method === "POST" && path === "/v1/gameCenterAppVersions") { world.links.push({ type: "gameCenterAppVersions", id: next("link"), release: body.data.relationships.appStoreVersion.data.id, attributes: { enabled: false } }); return reply({ data: world.links.at(-1) }, 201); }
    match = path.match(/^\/v1\/gameCenterAppVersions\/([^/]+)$/);
    if (request.method === "PATCH" && match) { const link = world.links.find(l => l.id === match[1]); Object.assign(link.attributes, body.data.attributes); return reply({ data: link }); }
    return reply({ errors: [{ detail: `bilinmeyen ${request.method} ${path}` }] }, 500);
  },
});

const script = new URL("asc.js", import.meta.url).pathname;
const run = async (...args) => {
  const child = Bun.spawn(["bun", script, ...args], { env: { ...process.env, ASC_ROOT: `http://127.0.0.1:${server.port}`, ASC_CONFIG: join(dir, "asc.json") }, stdout: "pipe", stderr: "pipe" });
  const [out, err, code] = [await new Response(child.stdout).text(), await new Response(child.stderr).text(), await child.exited];
  return { out, err, code };
};

let failures = 0;
const check = (ok, label) => { console.log(`${ok ? "tamam" : "HATA"}: ${label}`); if (!ok) failures++; };

const before = await run("board");
check(before.code === 0 && before.out.includes("Game Center yetenegi (com.baresudoku): kapali") && before.out.includes("skor tablosu com.baresudoku.level5: yok"), "board bos hesabi okur");
check(world.calls.every(c => c.startsWith("GET ")), "board yalniz okur");

const first = await run("board", "open");
check(first.code === 1 && first.err.includes("ur-PK"), "reddedilen dil adi raporlanir ve cikis 1");
check(world.capabilities.includes("GAME_CENTER"), "Game Center yetenegi acildi");
check(world.detail !== null, "uygulamada Game Center acildi");
check(world.tables.length === 5, "bes skor tablosu acildi");
check(world.tables.every((t, i) => t.attributes.vendorIdentifier === `com.baresudoku.level${i + 1}`), "kimlikler com.baresudoku.level1..5");
check(world.tables.every(t => t.attributes.defaultFormatter === "ELAPSED_TIME_SECOND" && t.attributes.scoreSortType === "ASC" && t.attributes.submissionType === "BEST_SCORE"), "sure bicimi, kucuk iyi, en iyi skor");
check(world.tables[0].attributes.referenceName === "Easy fastest time" && world.tables[4].attributes.referenceName === "Master fastest time", "referans adlari");
check(world.locales.length === 5 * (storeLocales.length - refused.size), "her tabloda magaza dillerinin adi");
check(world.locales.some(l => l.attributes.locale === "tr" && l.attributes.name === "Kolay") && world.locales.some(l => l.attributes.locale === "no" && l.attributes.name === "Lett") && world.locales.some(l => l.attributes.locale === "de-DE" && l.attributes.name === "Meister"), "adlar texts.json'dan dogru dille");
check(world.links.length === 2 && world.links.every(l => l.attributes.enabled) && !world.links.some(l => l.release === "ios-0"), "duzenlenebilir iOS ve Mac surumu baglandi, yayindaki surum degil");

refused.clear();
const posts = world.calls.filter(c => c.startsWith("POST ")).length;
const second = await run("board", "open");
check(second.code === 0, "ikinci board open hatasiz");
const added = world.calls.filter(c => c.startsWith("POST ")).length - posts;
check(added === 5, "ikinci calisma yalniz eksik dili ekler");
check(world.tables.length === 5 && world.links.length === 2, "ikinci calisma kopya acmaz");

const after = await run("board");
check(after.code === 0 && after.out.includes("Game Center yetenegi (com.baresudoku): acik") && !after.out.includes("eksik") && after.out.includes("IOS 3.0: Game Center acik"), "board sonucu okur");

server.stop();
rmSync(dir, { recursive: true, force: true });
console.log(failures ? `${failures} HATA` : "TAMAM");
process.exit(failures ? 1 : 0);
