const byId = (id) => document.getElementById(id);
const connect = byId("connect"), port = byId("port"), install = byId("install");
const status = byId("status"), error = byId("error"), progress = byId("progress");
const firmwareUrl = "../firmware/wanjufang.fwsc";
let access, firmware, Updater, pairs, selected;
let working = false, writing = false;

// FM-1_7831 is Wanjufang; the two digits after it are the version. The first two builds were both FM-1_783100.
function versionOf(product) {
  const digits = /^FM-1_7831(\d\d)/.exec(product)?.[1];
  return digits === undefined ? "" : digits === "00" ? "version 1 or 2" : `version ${Number(digits)}`;
}

function say(message) {
  error.textContent = "";
  if (status.textContent !== message) status.textContent = message;
}

function fail(message) {
  status.textContent = "";
  error.textContent = message;
}

function choices() {
  const ports = pairs(access);
  return ports.filter((p) => ports.filter((other) => other.output.id === p.output.id).length === 1);
}

// Keep unrelated MIDI devices that were connected at the start outside the
// updater session. Let the selected FM-1 reappear as its loader or firmware.
function updateAccess(pair) {
  function follow(readPorts, originalId) {
    const known = new Set(readPorts().keys());
    return () => {
      const live = [...readPorts()].filter(([, p]) => p.state !== "disconnected");
      const original = live.find(([id]) => id === originalId);
      if (original) return new Map([original]);
      const arrivals = live.filter(([id]) => !known.has(id));
      return new Map(arrivals.length === 1 ? arrivals : []);
    };
  }
  const inputs = follow(() => access.inputs, pair.input.id);
  const outputs = follow(() => access.outputs, pair.output.id);
  return { get inputs() { return inputs(); }, get outputs() { return outputs(); } };
}

let isStockLoader;
function checkDevice(identity) {
  if (!identity || !["fm-1", "ota-fm-1"].includes(identity.model.toLowerCase())) {
    throw new Error("This USB MIDI port did not answer as an FM-1. Check the cable and try another port.");
  }
  if (identity.open || isStockLoader(identity)) {
    throw new Error("This FM-1 is running M-VAVE Open or its stock update loader. Use the recovery guide to return to running stock firmware first.");
  }
}

async function identify() {
  selected = null;
  install.disabled = true;
  const pair = choices().find((p) => p.input.id === port.value);
  if (!pair || working) return;
  working = connect.disabled = port.disabled = true;
  say("Checking the selected USB port…");
  try {
    const identity = await new Updater(updateAccess(pair)).probe(pair.name);
    checkDevice(identity);
    selected = { pair, identity };
    install.disabled = false;
    say(`Found ${identity.text}${versionOf(identity.text) && `, Wanjufang ${versionOf(identity.text)}`}. Keep USB connected until installation finishes.`);
  } catch (e) {
    fail(e.message);
  } finally {
    working = connect.disabled = port.disabled = false;
  }
}

connect.addEventListener("click", async () => {
  selected = null;
  connect.disabled = install.disabled = true;
  progress.hidden = true;
  byId("port-controls").hidden = true;
  say("Looking for USB MIDI devices…");
  try {
    access ??= await navigator.requestMIDIAccess({ sysex: true });
    const ports = choices();
    if (!ports.length) {
      fail("No USB MIDI device found. Connect a powered-on FM-1 with a USB data cable and try again.");
      return;
    }
    port.replaceChildren(new Option("Choose the FM-1’s USB port", ""), ...ports.map((p) => new Option(p.name, p.input.id)));
    byId("port-controls").hidden = false;
    if (ports.length === 1) {
      port.value = ports[0].input.id;
      await identify();
    } else {
      say("Choose the USB port for your FM-1.");
    }
  } catch (e) {
    fail("MIDI access was unavailable. Allow MIDI in Chrome or Edge and try again.");
  } finally {
    connect.disabled = false;
  }
});
port.addEventListener("change", identify);

function showStep(step, detail, bytes, percent) {
  if (step === "start" || step === "verify") say("The FM-1 is checking the package…");
  if (step === "loader") say("Waiting for the FM-1 update loader…");
  if (step === "write") {
    if (percent != null) progress.value = Math.min(99, percent);
    say(percent == null ? "Writing Wanjufang…" : `Writing Wanjufang… ${Math.floor(progress.value)}%`);
  }
  if (step === "reboot") say("Waiting for the FM-1 to restart…");
}

async function flash(target) {
  const pair = choices().find((p) => p.input.id === target.pair.input.id && p.output.id === target.pair.output.id);
  if (!pair) throw new Error("The selected FM-1 disconnected. Connect it again before installing.");
  const updater = new Updater(updateAccess(pair));
  updater.allow(pair.name);
  const device = await updater.find(null, pair.name);
  const identity = device?.id;
  try {
    checkDevice(identity);
    if (identity.text !== target.identity.text) throw new Error("The FM-1 identity changed. Check the connected device and try again.");
    if (identity.model.toLowerCase() === "ota-fm-1") {
      device.link.close();
      if (!await updater.resume(firmware.image, showStep, firmware.product)) {
        throw new Error("The update did not finish. Reconnect the FM-1 and try again with this package.");
      }
    } else {
      await updater.stages(device, firmware.image, firmware.product, showStep);
    }
  } finally {
    device?.link.close();
    updater.unwatch();
  }
}

install.addEventListener("click", async () => {
  if (!selected || working) return;
  working = writing = connect.disabled = port.disabled = install.disabled = true;
  progress.hidden = false;
  progress.removeAttribute("value");
  say("Checking the selected FM-1 before writing…");
  try {
    if (navigator.locks) {
      await navigator.locks.request("wanjufang-fm1-install", { ifAvailable: true }, async (lock) => {
        if (!lock) throw new Error("Another Wanjufang tab is already installing firmware.");
        await flash(selected);
      });
    } else {
      await flash(selected);
    }
    progress.value = 100;
    say(`Wanjufang ${versionOf(firmware.product)} is installed. The FM-1 restarted as ${firmware.product}.`);
  } catch (e) {
    progress.hidden = true;
    fail(e.message);
  } finally {
    selected = null;
    working = writing = connect.disabled = false;
    port.disabled = false;
    byId("port-controls").hidden = true;
  }
});
byId("back").addEventListener("click", (event) => { if (writing) event.preventDefault(); });
window.addEventListener("beforeunload", (event) => {
  if (writing) { event.preventDefault(); event.returnValue = true; }
});

async function prepare() {
  try {
    const response = await fetch(firmwareUrl, { cache: "no-store" });
    if (!response.ok) throw new Error("No Wanjufang firmware package found. Build app/build/wanjufang.fwsc and restart the preview.");
    const raw = new Uint8Array(await response.arrayBuffer());
    const modules = await Promise.all([import("./fm1pkg.js"), import("./fm1ota.js"), import("./fm1ports.js")])
      .catch(() => { throw new Error("The installer needs the fm1-base checkout. Run ./build.sh --web and restart the preview."); });
    const [{ productOf, logicalImage, checkUfw }, ota, ports] = modules;
    const product = productOf(raw), image = logicalImage(raw);
    checkUfw(image);
    if (!/^FM-1_7831\d{2,6}$/.test(product) || !ota.hasLoader(image)) {
      throw new Error("This package is missing the Wanjufang identity or its FM-1 update loader.");
    }
    firmware = { product, image };
    Updater = ota.Updater;
    isStockLoader = ota.IS_MVAVE_LOADER;
    pairs = ports.pairs;
    const id = document.createElement("small");
    id.textContent = ` The FM-1 will answer as ${product}.`;
    byId("package").replaceChildren(`Ready: ${versionOf(product)}`, id);
    byId("download").hidden = false;
    if (!navigator.requestMIDIAccess) {
      fail("USB MIDI is unavailable in this browser. Open this same address in Chrome or Edge to install.");
      return;
    }
    connect.disabled = false;
  } catch (e) {
    byId("package").textContent = "";
    fail(e.message);
  }
}

prepare();
