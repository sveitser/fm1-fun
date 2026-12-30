// The site in a real browser: switches the simulator on, plays keys, turns to the dinosaurs, and opens the installer.
//     python3 tools/export_site.py && node tests/browser.cjs [picture folder]      (needs Playwright and its Chromium)
const { chromium } = require("playwright");
const http = require("http"), fs = require("fs"), path = require("path");
const site = path.join(__dirname, "..", "site"), shots = process.argv[2];
const kinds = { ".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".wasm": "application/wasm" };
const server = http.createServer((q, r) => {
  const name = path.join(site, decodeURI(new URL(q.url, "http://x").pathname).replace(/\/$/, "/index.html"));
  if (!name.startsWith(site) || !fs.existsSync(name)) return r.writeHead(404).end();
  r.writeHead(200, { "Content-Type": kinds[path.extname(name)] || "application/octet-stream" }).end(fs.readFileSync(name));
});
const check = (ok, what) => { console.log(ok ? "  ok" : "FAIL", what); if (!ok) process.exitCode = 1; };
(async () => {
  await new Promise((done) => server.listen(0, "127.0.0.1", done));
  const url = `http://127.0.0.1:${server.address().port}/`;
  const browser = await chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] });
  try {
    const page = await browser.newPage({ viewport: { width: 1100, height: 1000 }, deviceScaleFactor: 2 });
    const errors = [], missing = [];
    page.on("pageerror", (e) => errors.push(e.message));
    page.on("response", (r) => { if (r.status() >= 400 && !/favicon|\/reader\/|parts\.js/.test(r.url())) missing.push(r.url()); });
    const screen = () => page.$eval("#screen", (c) => c.toDataURL());
    await page.goto(url);
    await page.click("#go");
    await page.waitForFunction(() => document.getElementById("start").hidden, null, { timeout: 15000 });
    await page.waitForTimeout(1500);
    const pony = await screen();
    const turn = async (name) => { await page.getByRole("button", { name }).focus(); await page.keyboard.press("ArrowUp"); await page.waitForTimeout(1600); };
    if (shots) await page.screenshot({ path: path.join(shots, "simulator.png") });
    await turn(/^presets/i);
    const spino = await screen();
    check(pony !== spino, "PRESETS changes the picture");
    await turn(/^algorithm/i);
    check(spino !== await screen(), "ALGORITHM changes the picture");
    await page.keyboard.press("a");
    await page.waitForTimeout(200);
    if (shots) await page.screenshot({ path: path.join(shots, "simulator-dino.png") });
    for (const width of [390, 768]) {
      await page.setViewportSize({ width, height: 800 });
      check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), `no sideways scroll at ${width}`);
    }
    await page.goto(url + "install/");
    await page.waitForFunction(() => /\d/.test(document.getElementById("package").textContent) || document.getElementById("error").textContent, null, { timeout: 10000 });
    const trouble = (await page.textContent("#error")).trim();
    check(!trouble || /MIDI/.test(trouble), "the installer accepts the firmware: " + (await page.textContent("#package")).trim());
    const version = /^id_prefix = "FM-1_7831(\d\d)"/m.exec(fs.readFileSync(path.join(__dirname, "../app/fm1.toml"), "utf8"))[1];
    check((await page.textContent("#package")).includes(`version ${Number(version)} `), "the installer says which version it holds");
    check(!errors.length, "no script errors " + errors.join("; "));
    check(!missing.length, "nothing missing " + missing.join(" "));
  } finally { await browser.close(); server.close(); }
})().catch((e) => { console.error(e); process.exit(1); });
