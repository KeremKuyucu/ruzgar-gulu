import { loadFiles, saveChanges } from "./storage.js";
import { Terminal } from "./terminal.js";

const STDIN_CAPACITY = 64 * 1024;

const $ = (id) => document.getElementById(id);
const terminal = new Terminal($("terminal"));
const form = $("input-form");
const input = $("input");
const submit = $("submit");
const encoder = new TextEncoder();

let files = new Map();
let worker = null;
let shared = null;
let queue = []; // Programa henuz verilmemis girdiler: { text, bytes }
let waiting = false;

const notice = (text) => terminal.write(`\x1b[0m\n\x1b[2m[${text}]\x1b[0m\n`);

/* --- Program --- */

function start() {
  const decoders = { stdout: new TextDecoder(), stderr: new TextDecoder() };
  const handlers = {
    output: ({ stream, data }) => terminal.write(decoders[stream].decode(data, { stream: true })),
    stdin: () => {
      waiting = true;
      deliverInput();
    },
    files: updateFiles,
    exit: ({ code }) => finish(`Program sonlandı, çıkış kodu ${code}`),
    crash: ({ message }) => finish(`Program çöktü: ${message}`),
  };

  shared = new SharedArrayBuffer(8 + STDIN_CAPACITY);
  worker = new Worker(new URL("./worker.js", import.meta.url), { type: "module" });
  worker.onmessage = ({ data }) => handlers[data.type](data);
  worker.onerror = (event) => finish(`Program başlatılamadı: ${event.message ?? "worker yüklenemedi"}`);
  worker.postMessage({ shared, files });
  setRunning(true);
}

function finish(message) {
  worker.terminate();
  worker = null;
  queue = [];
  waiting = false;
  notice(message);
  setRunning(false);
}

function setRunning(running) {
  form.dataset.state = running ? "running" : "exited";
  input.disabled = !running;
  input.placeholder = running ? "Yanıtınızı yazın…" : "Program kapandı";
  submit.textContent = running ? "Gönder" : "Yeniden başlat";
  if (matchMedia("(pointer: fine)").matches) (running ? input : submit).focus();
}

/* --- stdin --- */

// Yalnizca worker Atomics.wait'te beklerken yazar; girdi, sorusu goruldukten sonra yankilanir.
function deliverInput() {
  if (!waiting || queue.length === 0) return;
  waiting = false;
  const next = queue[0];
  const chunk = next.bytes.subarray(0, STDIN_CAPACITY);
  next.bytes = next.bytes.subarray(STDIN_CAPACITY);
  if (next.bytes.length === 0) {
    queue.shift();
    terminal.write(next.text);
  }

  const control = new Int32Array(shared, 0, 2);
  new Uint8Array(shared, 8).set(chunk);
  control[1] = chunk.length;
  Atomics.store(control, 0, 1);
  Atomics.notify(control, 0);
}

function sendInput(text) {
  queue.push({ text, bytes: encoder.encode(text) });
  deliverInput();
}

form.addEventListener("submit", (event) => {
  event.preventDefault();
  if (!worker) return start();
  sendInput(`${input.value}\n`);
  input.value = "";
  $("terminal").scrollTop = $("terminal").scrollHeight;
});

input.addEventListener("keydown", (event) => {
  if (event.ctrlKey && event.key === "d" && input.value === "") {
    event.preventDefault();
    sendInput(""); // EOF
  }
});

/* --- Dosyalar --- */

let persistRequested = false;

async function updateFiles({ put, remove }) {
  for (const path of remove) files.delete(path);
  for (const [path, data] of put) files.set(path, data);
  renderFiles();
  try {
    await saveChanges(put, remove);
    if (!persistRequested) {
      persistRequested = true;
      await navigator.storage?.persist?.();
    }
  } catch (err) {
    notice(`Dosyalar kaydedilemedi: ${err?.message ?? err}`);
  }
}

function renderFiles() {
  const paths = [...files.keys()].filter((path) => !path.endsWith("/")).sort();
  $("file-count").textContent = paths.length;
  $("files-empty").hidden = paths.length > 0;
  $("file-list").replaceChildren(
    ...paths.map((path) => {
      const item = document.createElement("li");
      const name = document.createElement("span");
      const size = document.createElement("small");
      const button = document.createElement("button");
      name.textContent = path;
      size.textContent = `${files.get(path).length.toLocaleString("tr")} bayt`;
      button.type = "button";
      button.textContent = "İndir";
      button.setAttribute("aria-label", `${path} dosyasını indir`);
      button.addEventListener("click", () => download(path));
      item.append(name, size, button);
      return item;
    }),
  );
}

function download(path) {
  const url = URL.createObjectURL(new Blob([files.get(path)]));
  const link = document.createElement("a");
  link.href = url;
  link.download = path.split("/").pop();
  link.click();
  setTimeout(() => URL.revokeObjectURL(url), 10_000);
}

$("files-button").addEventListener("click", () => $("files-dialog").showModal());

/* --- Mobil klavye --- */

// iOS klavye acilinca sayfayi kucultmez; giris kutusu klavyenin ustunde kalsin.
const fitViewport = () => {
  const { height, offsetTop } = window.visualViewport;
  document.body.style.height = `${height}px`;
  document.body.style.transform = `translateY(${offsetTop}px)`;
  $("terminal").scrollTop = $("terminal").scrollHeight;
};
window.visualViewport?.addEventListener("resize", fitViewport);
window.visualViewport?.addEventListener("scroll", fitViewport);

/* --- Baslangic --- */

if (!window.crossOriginIsolated) {
  notice("SharedArrayBuffer kullanılamıyor: sunucu COOP/COEP başlıklarını göndermeli ve sayfa HTTPS veya localhost üzerinden açılmalı");
} else {
  try {
    files = await loadFiles();
  } catch (err) {
    notice(`Kalıcı depo açılamadı, dosyalar bu oturumla sınırlı: ${err?.message ?? err}`);
  }
  renderFiles();
  start();
}
