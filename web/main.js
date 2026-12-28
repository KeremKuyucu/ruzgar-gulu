// Sayfa ile worker arasindaki genel kopru: terminal, girdi kutusu, dosya listesi.
import { openStorage } from "./storage.js";
import { Terminal } from "./terminal.js";

const STDIN_CAPACITY = 64 * 1024;
const $ = (id) => document.getElementById(id);

const terminal = new Terminal($("terminal"));
const encoder = new TextEncoder();
const desktop = matchMedia("(hover: hover)").matches;

const notice = (text, color = 33) => terminal.write(`\x1b[0m\n\x1b[1;${color}m${text}\x1b[0m\n`);
const setStatus = (state, text) => {
  $("status").dataset.state = state;
  $("status").textContent = text;
};

// --- Dosyalar -------------------------------------------------------------

let files = new Map();
let storage;

async function loadFiles() {
  try {
    storage = await openStorage();
    files = await storage.load();
  } catch (error) {
    notice(`Kalıcı depolama açılamadı, dosyalar sayfa kapanınca silinir: ${error?.message}`);
  }
  renderFiles();
}

function updateFiles({ changed, removed }) {
  for (const [path, data] of changed) files.set(path, data);
  for (const path of removed) files.delete(path);
  renderFiles();
  storage?.save(changed, removed).catch((error) => notice(`Dosyalar kaydedilemedi: ${error?.message}`, 31));
}

function download(path) {
  const link = document.createElement("a");
  link.href = URL.createObjectURL(new Blob([files.get(path)]));
  link.download = path.split("/").pop();
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 10_000);
}

const formatSize = (bytes) => (bytes < 1024 ? `${bytes} B` : `${(bytes / 1024).toFixed(1)} KB`);

function renderFiles() {
  $("file-count").textContent = files.size;
  $("no-files").hidden = files.size > 0;
  $("file-list").replaceChildren(
    ...[...files].sort(([a], [b]) => a.localeCompare(b)).map(([path, data]) => {
      const item = $("file-item").content.cloneNode(true);
      item.querySelector(".name").textContent = path;
      item.querySelector(".size").textContent = formatSize(data.length);
      const button = item.querySelector("button");
      button.setAttribute("aria-label", `${path} dosyasını indir`);
      button.onclick = () => download(path);
      return item;
    }),
  );
}

// --- Program --------------------------------------------------------------

let worker;
let control;
let stdin;
let waiting = false;
let input = []; // programa henuz verilmemis satirlar

/** Program bekliyorsa siradaki girdiyi paylasilan bellege yazip uyandirir. */
function deliver() {
  if (!waiting || input.length === 0) return;
  const next = input.shift();
  const chunk = next.bytes.subarray(0, STDIN_CAPACITY);
  if (chunk.length < next.bytes.length) input.unshift({ bytes: next.bytes.subarray(chunk.length) });
  if (next.echo) terminal.write(next.echo); // gercek terminal gibi yazilani goster

  waiting = false;
  setStatus("running", "Çalışıyor");
  stdin.set(chunk);
  control[1] = chunk.length;
  Atomics.store(control, 0, 1);
  Atomics.notify(control, 0);
}

function finish(text, color) {
  worker.terminate();
  waiting = false;
  notice(text, color);
  setStatus("stopped", "Durdu");
  $("input-form").hidden = true;
  $("restart").hidden = false;
  if (desktop) $("restart").focus();
}

function start() {
  const shared = new SharedArrayBuffer(8 + STDIN_CAPACITY);
  control = new Int32Array(shared, 0, 2);
  stdin = new Uint8Array(shared, 8);
  waiting = false;
  input = [];
  $("input-form").hidden = false;
  $("restart").hidden = true;
  setStatus("running", "Çalışıyor");
  if (desktop) $("input").focus();

  const decoder = new TextDecoder(); // cok baytli karakterler parcalar arasinda bolunebilir
  worker = new Worker(new URL("./worker.js", import.meta.url), { type: "module" });
  worker.onerror = (event) => finish(`[Program başlatılamadı: ${event.message ?? "worker yüklenemedi"}]`, 31);
  worker.onmessage = ({ data: message }) => {
    if (message.type === "output") terminal.write(decoder.decode(message.data, { stream: true }));
    else if (message.type === "files") updateFiles(message);
    else if (message.type === "exit") finish(`[Program sonlandı, çıkış kodu: ${message.code}]`, message.code ? 31 : 32);
    else if (message.type === "crash") finish(`[Program çöktü: ${message.reason}]`, 31);
    else if (message.type === "stdin") {
      waiting = true;
      setStatus("waiting", "Girdi bekliyor");
      deliver();
    }
  };
  worker.postMessage({ shared, files: [...files] });
}

// --- Arayuz ---------------------------------------------------------------

$("input-form").onsubmit = (event) => {
  event.preventDefault();
  const line = `${$("input").value}\n`;
  $("input").value = "";
  input.push({ bytes: encoder.encode(line), echo: line });
  deliver();
  terminal.scrollToEnd();
};
$("restart").onclick = () => {
  terminal.clear();
  start();
};
$("show-files").onclick = () => $("files").showModal();
$("files").onclick = (event) => {
  if (event.target === $("files")) $("files").close(); // arka plana tiklandi
};
$("terminal").onclick = () => {
  if (desktop && getSelection().isCollapsed) $("input").focus();
};

// iOS'ta ekran klavyesi 100dvh'yi kucultmez; gorunen yuksekligi kendimiz izleriz.
const fitViewport = () => {
  document.documentElement.style.setProperty("--height", `${visualViewport.height}px`);
  scrollTo(0, 0);
  terminal.scrollToEnd();
};
visualViewport?.addEventListener("resize", fitViewport);

await loadFiles();
if (crossOriginIsolated) start();
else {
  setStatus("stopped", "Durdu");
  $("input-form").hidden = true;
  notice("SharedArrayBuffer kapalı: sunucu COOP same-origin ve COEP require-corp başlıklarını göndermeli.", 31);
}
