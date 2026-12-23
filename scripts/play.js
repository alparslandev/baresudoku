import { readFileSync } from "fs";
import { createSign } from "crypto";

const PKG = "com.baresudoku";
const API = `https://androidpublisher.googleapis.com/androidpublisher/v3/applications/${PKG}`;
const UPLOAD = `https://androidpublisher.googleapis.com/upload/androidpublisher/v3/applications/${PKG}`;
const STORE = new URL("../android/store/", import.meta.url);
const MANIFEST = new URL("../android/AndroidManifest.xml", import.meta.url);
const PLAY_LANG = { en: "en-US", tr: "tr-TR" };
const b64 = s => Buffer.from(s).toString("base64url");

async function token() {
  const sa = JSON.parse(readFileSync(`${process.env.HOME}/.baresudoku/play.json`, "utf8"));
  const now = Math.floor(Date.now() / 1000);
  const header = b64(JSON.stringify({ alg: "RS256", typ: "JWT" }));
  const claims = b64(JSON.stringify({ iss: sa.client_email, scope: "https://www.googleapis.com/auth/androidpublisher", aud: "https://oauth2.googleapis.com/token", iat: now, exp: now + 3600 }));
  const signer = createSign("RSA-SHA256");
  signer.update(`${header}.${claims}`);
  const jwt = `${header}.${claims}.${signer.sign(sa.private_key, "base64url")}`;
  const r = await fetch("https://oauth2.googleapis.com/token", {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body: new URLSearchParams({ grant_type: "urn:ietf:params:oauth:grant-type:jwt-bearer", assertion: jwt }),
  });
  if (!r.ok) throw new Error(`token ${r.status}: ${await r.text()}`);
  return (await r.json()).access_token;
}

async function call(tok, method, url, body, type = "application/json") {
  const send = () => fetch(url, {
    method,
    headers: { Authorization: `Bearer ${tok}`, "Content-Type": type },
    body: body === undefined ? undefined : type === "application/json" ? JSON.stringify(body) : body,
  });
  let r = await send();
  for (let attempt = 1; method === "GET" && r.status >= 500 && attempt <= 3; attempt++) {
    await Bun.sleep(1000 * attempt);
    r = await send();
  }
  const text = await r.text();
  if (!r.ok) throw new Error(`${method} ${url} ${r.status}: ${text}`);
  return text ? JSON.parse(text) : {};
}

async function withEdit(fn) {
  const tok = await token();
  const edit = (await call(tok, "POST", `${API}/edits`, {})).id;
  await fn(tok, edit);
  await call(tok, "POST", `${API}/edits/${edit}:commit`);
}

function manifestVersionCode() {
  return readFileSync(MANIFEST, "utf8").match(/android:versionCode="(\d+)"/)[1];
}

async function upload(tok, edit, aab) {
  try {
    return String((await call(tok, "POST", `${UPLOAD}/edits/${edit}/bundles?uploadType=media`, readFileSync(aab), "application/octet-stream")).versionCode);
  } catch (e) {
    if (!/already been used/.test(String(e.message))) throw e;
    const code = manifestVersionCode();
    const existing = (await call(tok, "GET", `${API}/edits/${edit}/bundles`)).bundles || [];
    if (!existing.some(b => String(b.versionCode) === code)) throw e;
    console.log(`Play: versionCode ${code} zaten yuklu, mevcut paket kullaniliyor`);
    return code;
  }
}

async function publish(aab, version, track, status) {
  const notes = JSON.parse(readFileSync(new URL("../release-notes.json", import.meta.url), "utf8"));
  await withEdit(async (tok, edit) => {
    const versionCode = await upload(tok, edit, aab);
    await call(tok, "PUT", `${API}/edits/${edit}/tracks/${track}`, {
      track,
      releases: [{
        name: version,
        versionCodes: [versionCode],
        status,
        releaseNotes: Object.entries(notes).map(([lang, text]) => ({ language: PLAY_LANG[lang], text })),
      }],
    });
    console.log(`Play: ${version} (versionCode ${versionCode}) ${track} kanalinda, durum ${status}`);
  });
}

const RETRYABLE = /draft app|precondition/i;

async function release(aab, version, track) {
  const attempts = [[track, "completed"], [track, "draft"]];
  for (const fallback of ["alpha", "internal"]) if (fallback !== track) attempts.push([fallback, "completed"], [fallback, "draft"]);
  let last;
  for (const [t, status] of attempts) {
    try {
      await publish(aab, version, t, status);
      if (t !== track) console.log(`Play: ${track} kanali henuz acik degil, ${t} kanali kullanildi`);
      if (status === "draft") console.log(`Play: uygulama henuz yayinlanmamis, ${version} ${t} kanalina taslak olarak yuklendi; Play Console'da Surumu incele ve Yayinla ile gonder`);
      return;
    } catch (e) {
      last = e;
      if (!RETRYABLE.test(String(e.message))) throw e;
      console.log(`Play: ${t}/${status} reddedildi: ${String(e.message).replace(/\s+/g, " ").slice(0, 160)}`);
    }
  }
  throw last;
}

const PHONE_SHOTS = ["1-board.png", "2-lock.png", "3-hint.png", "4-menu.png", "5-dark.png"];

async function replaceImages(tok, edit, lang, type, files) {
  await call(tok, "DELETE", `${API}/edits/${edit}/listings/${lang}/${type}`);
  for (const file of files) {
    await call(tok, "POST", `${UPLOAD}/edits/${edit}/listings/${lang}/${type}?uploadType=media`, readFileSync(new URL(file, STORE)), "image/png");
  }
}

async function feature() {
  await withEdit(async (tok, edit) => {
    const langs = ((await call(tok, "GET", `${API}/edits/${edit}/listings`)).listings || []).map(l => l.language);
    for (const lang of langs) await replaceImages(tok, edit, lang, "featureGraphic", ["feature.png"]);
    console.log(`Play: tanitim gorseli guncellendi (${langs.length} dil)`);
  });
}

async function shots() {
  await withEdit(async (tok, edit) => {
    const langs = ((await call(tok, "GET", `${API}/edits/${edit}/listings`)).listings || []).map(l => l.language);
    for (const lang of langs) await replaceImages(tok, edit, lang, "phoneScreenshots", PHONE_SHOTS);
    console.log(`Play: telefon ekran goruntuleri guncellendi (${langs.join(", ")})`);
  });
}

function playFull(lang, full, replacements) {
  for (const [from, to] of replacements[lang] || []) {
    if (!full.includes(from)) throw new Error(`${lang}: android/play/listing.json metni listing.json'da yok: ${from}`);
    full = full.replace(from, to);
  }
  return full;
}

async function listing() {
  const texts = JSON.parse(readFileSync(new URL("listing.json", STORE), "utf8"));
  const replacements = JSON.parse(readFileSync(new URL("../android/play/listing.json", import.meta.url), "utf8"));
  for (const [lang, l] of Object.entries(texts)) l.full = playFull(lang, l.full, replacements);
  const images = [
    ["icon", ["icon-512.png"]],
    ["featureGraphic", ["feature.png"]],
    ["phoneScreenshots", PHONE_SHOTS],
  ];
  await withEdit(async (tok, edit) => {
    for (const [lang, l] of Object.entries(texts)) {
      await call(tok, "PUT", `${API}/edits/${edit}/listings/${lang}`, { language: lang, title: l.title, shortDescription: l.short, fullDescription: l.full });
      for (const [type, files] of images) await replaceImages(tok, edit, lang, type, files);
    }
    console.log("Play: magaza metinleri ve gorseller guncellendi");
  });
}

const IMAGE_TYPES = ["icon", "featureGraphic", "phoneScreenshots", "sevenInchScreenshots", "tenInchScreenshots"];
const FIELDS = { title: "title", shortDescription: "short", fullDescription: "full" };

async function check() {
  const texts = JSON.parse(readFileSync(new URL("listing.json", STORE), "utf8"));
  const replacements = JSON.parse(readFileSync(new URL("../android/play/listing.json", import.meta.url), "utf8"));
  for (const [lang, l] of Object.entries(texts)) l.full = playFull(lang, l.full, replacements);
  const tok = await token();
  const edit = (await call(tok, "POST", `${API}/edits`, {})).id;
  try {
    const live = Object.fromEntries(((await call(tok, "GET", `${API}/edits/${edit}/listings`)).listings || []).map(l => [l.language, l]));
    const missing = Object.keys(texts).filter(lang => !live[lang]);
    const different = Object.keys(texts).filter(lang => live[lang] && Object.entries(FIELDS).some(([play, ours]) => live[lang][play] !== texts[lang][ours]));
    const extra = Object.keys(live).filter(lang => !texts[lang]);
    console.log(`Play'de ${Object.keys(live).length} dil, depoda ${Object.keys(texts).length} dil`);
    console.log(`eksik (${missing.length}): ${missing.join(", ") || "-"}`);
    console.log(`farkli (${different.length}): ${different.join(", ") || "-"}`);
    console.log(`yalniz Play'de (${extra.length}): ${extra.join(", ") || "-"}`);
    console.log(`video: ${Object.values(live).filter(l => l.video).length} dilde`);
    const counts = {};
    for (const lang of Object.keys(live)) {
      for (const type of IMAGE_TYPES) {
        const n = ((await call(tok, "GET", `${API}/edits/${edit}/listings/${lang}/${type}`)).images || []).length;
        counts[type] = counts[type] || {};
        counts[type][n] = (counts[type][n] || 0) + 1;
      }
    }
    for (const type of IMAGE_TYPES) console.log(`${type}: ${Object.entries(counts[type] || {}).map(([n, langs]) => `${langs} dilde ${n}`).join(", ")}`);
  } finally {
    await call(tok, "DELETE", `${API}/edits/${edit}`);
  }
}

const [cmd, ...args] = process.argv.slice(2);
if (cmd === "release" && args.length >= 2) await release(args[0], args[1], args[2] || "production");
else if (cmd === "listing") await listing();
else if (cmd === "shots") await shots();
else if (cmd === "feature") await feature();
else if (cmd === "check") await check();
else {
  console.error("kullanim: bun scripts/play.js release <aab> <surum> [kanal] | listing | shots | feature | check");
  process.exit(1);
}
