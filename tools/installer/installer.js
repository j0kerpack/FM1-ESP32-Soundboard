// Flashes the firmware image embedded in the page and shows the serial log.
// Uses esptool-js (Espressif, Apache-2.0) over the browser's Web Serial API.
import { ESPLoader, Transport } from "esptool-js";
import MD5 from "crypto-js/md5.js";
import Latin1 from "crypto-js/enc-latin1.js";

const FLASH_BAUD = 460800;
const LOG_BAUD = 115200;

const $ = (id) => document.getElementById(id);
const out = $("out");
const firmware = JSON.parse($("firmware-info").textContent);

let port = null;      // the chosen serial port, kept between actions
let reader = null;    // active log reader, if the log is running
let logClosed = null; // resolves when the log loop has released the port

function print(text) {
  out.textContent += text;
  out.scrollTop = out.scrollHeight;
}

function status(text) {
  $("status").textContent = text;
}

function setBusy(busy) {
  for (const id of ["flash", "log", "stop"]) $(id).disabled = busy;
}

function firmwareBytes() {
  // A binary string, one char per byte: the form esptool-js takes.
  return atob($("firmware-data").textContent.trim());
}

async function choosePort() {
  if (!port) port = await navigator.serial.requestPort();
  return port;
}

async function stopLog() {
  if (!reader) return;
  await reader.cancel();
  await logClosed;
}

async function startLog(reset) {
  await stopLog();
  const p = await choosePort();
  await p.open({ baudRate: LOG_BAUD });
  if (reset) {
    // RTS drives EN through the board's auto-reset circuit; DTR low keeps
    // GPIO 0 high so the chip starts the application, not the boot loader.
    await p.setSignals({ dataTerminalReady: false, requestToSend: true });
    await new Promise((r) => setTimeout(r, 100));
    await p.setSignals({ dataTerminalReady: false, requestToSend: false });
  }
  status("Serial log running at " + LOG_BAUD + " baud.");
  reader = p.readable.getReader();
  const decoder = new TextDecoder();
  logClosed = (async () => {
    try {
      for (;;) {
        const { value, done } = await reader.read();
        if (done) break;
        print(decoder.decode(value, { stream: true }));
      }
    } catch (e) {
      print("\n[log stopped: " + e.message + "]\n");
    } finally {
      reader.releaseLock();
      reader = null;
      await p.close().catch(() => {});
      status("Serial log stopped.");
    }
  })();
}

// Frees the port after flashing, also after a failed connect. Done here and
// not with transport.disconnect(), which waits for the stream lock for ever
// if the port does not replace its stream after a cancel.
async function releasePort(transport, p) {
  const r = transport.reader;
  transport.reader = undefined;
  if (r) {
    await r.cancel().catch(() => {});
    try { r.releaseLock(); } catch (e) { /* already released */ }
  }
  await p.close().catch(() => {});
}

async function flash() {
  await stopLog();
  const p = await choosePort();
  const transport = new Transport(p, false);
  const terminal = {
    clean() {},
    writeLine(s) { print(s + "\n"); },
    write(s) { print(s); },
  };
  try {
    const loader = new ESPLoader({
      transport,
      baudrate: FLASH_BAUD,
      romBaudrate: LOG_BAUD,
      terminal,
      // Open the file with "#debug" appended to the address for a protocol trace.
      debugLogging: location.hash === "#debug",
    });
    status("Connecting to the boot loader...");
    const chip = await loader.main();
    if (!chip.includes(firmware.chip)) {
      throw new Error("This image is for " + firmware.chip + ", but the board reports: " + chip);
    }
    status("Writing " + firmware.size + " bytes...");
    await loader.writeFlash({
      fileArray: [{ data: firmwareBytes(), address: 0 }],
      flashSize: "keep",
      flashMode: "keep",
      flashFreq: "keep",
      eraseAll: false,
      compress: true,
      reportProgress(_index, written, total) {
        $("progress").value = written / total;
      },
      calculateMD5Hash: (image) => MD5(Latin1.parse(image)).toString(),
    });
    await loader.after("hard_reset");
    print("\n[flash written and verified, board reset]\n\n");
  } finally {
    await releasePort(transport, p);
  }
  await startLog(true);
}

function run(action) {
  return async () => {
    setBusy(true);
    try {
      await action();
    } catch (e) {
      status("Error: " + e.message);
      print("\n[error: " + e.message + "]\n");
    } finally {
      setBusy(false);
    }
  };
}

$("name").textContent = firmware.name;
$("details").textContent =
  "Build " + firmware.version + ", " + firmware.size + " bytes, for " + firmware.chip +
  ", SHA-256 " + firmware.sha256;

if (!("serial" in navigator)) {
  status("This browser has no Web Serial. Open this file in Chrome or Edge on a computer.");
  setBusy(true);
} else {
  $("flash").onclick = run(flash);
  $("log").onclick = run(() => startLog(true));
  $("stop").onclick = run(stopLog);
  $("copy").onclick = () => navigator.clipboard.writeText(out.textContent);
  $("clear").onclick = () => { out.textContent = ""; };
}
