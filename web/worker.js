// WASM programini calistirir. Programa ozel hicbir sey bilmez:
// yalnizca stdin, stdout/stderr ve dosya koprusudur.
import {
  ConsoleStdout, Directory, Fd, File, PreopenDirectory, WASI, wasi as defs,
} from "./wasi/index.js";

const same = (a, b) => a.length === b.length && a.every((byte, i) => byte === b[i]);

/** Okuma istegini ana is parcacigina iletir ve cevap gelene kadar uyur. */
class BlockingStdin extends Fd {
  pending = new Uint8Array();

  constructor(shared, beforeWait) {
    super();
    this.control = new Int32Array(shared, 0, 2); // [hazir mi, bayt sayisi]
    this.bytes = new Uint8Array(shared, 8);
    this.beforeWait = beforeWait;
  }

  fd_fdstat_get() {
    return { ret: 0, fdstat: new defs.Fdstat(defs.FILETYPE_CHARACTER_DEVICE, 0) };
  }

  fd_read(size) {
    if (this.pending.length === 0) {
      this.beforeWait();
      postMessage({ type: "stdin" });
      Atomics.wait(this.control, 0, 0);
      this.pending = this.bytes.slice(0, this.control[1]);
      Atomics.store(this.control, 0, 0);
    }
    const data = this.pending.slice(0, size);
    this.pending = this.pending.slice(data.length);
    return { ret: 0, data };
  }
}

/** { "a/b.txt": bayt } kayitlarindan dizin agaci kurar. */
function buildTree(files) {
  const root = new Map();
  for (const [path, data] of files) {
    const parts = path.split("/");
    const name = parts.pop();
    let level = root;
    for (const part of parts) {
      if (!level.has(part)) level.set(part, new Directory(new Map()));
      level = level.get(part).contents;
    }
    level.set(name, new File(data));
  }
  return root;
}

function* walk(contents, prefix = "") {
  for (const [name, entry] of contents) {
    if (entry instanceof Directory) yield* walk(entry.contents, `${prefix}${name}/`);
    else yield [prefix + name, entry.data];
  }
}

onmessage = async ({ data: { shared, files } }) => {
  const root = buildTree(files);
  const saved = new Map(files);

  // Son bildirimden beri degisen ve silinen dosyalari bildirir.
  const syncFiles = () => {
    const changed = [];
    const seen = new Set();
    for (const [path, data] of walk(root)) {
      seen.add(path);
      const old = saved.get(path);
      if (old && same(old, data)) continue;
      const copy = data.slice();
      saved.set(path, copy);
      changed.push([path, copy]);
    }
    const removed = [...saved.keys()].filter((path) => !seen.has(path));
    removed.forEach((path) => saved.delete(path));
    if (changed.length || removed.length) postMessage({ type: "files", changed, removed });
  };

  const output = () => new ConsoleStdout((data) => postMessage({ type: "output", data: data.slice() }));
  const runtime = new WASI(["program"], [], [
    new BlockingStdin(shared, syncFiles),
    output(),
    output(),
    new PreopenDirectory(".", root),
  ], { debug: false });

  // Dosya kapaninca, silinince ya da adi degisince beklemeden kaydet.
  const imports = { ...runtime.wasiImport };
  for (const call of ["fd_close", "fd_sync", "path_unlink_file", "path_rename"]) {
    imports[call] = (...args) => {
      const result = runtime.wasiImport[call](...args);
      syncFiles();
      return result;
    };
  }

  let message;
  try {
    const { instance } = await WebAssembly.instantiateStreaming(
      fetch(new URL("./program.wasm", import.meta.url)),
      { wasi_snapshot_preview1: imports },
    );
    message = { type: "exit", code: runtime.start(instance) };
  } catch (error) {
    message = { type: "crash", reason: String(error?.message ?? error) };
  }
  syncFiles();
  postMessage(message);
};
