// WASM programini calistiran worker. Programa ozel hicbir sey bilmez:
// stdin/stdout/stderr ve bellek ici dosya sistemi koprusudur.
import {
  ConsoleStdout,
  Directory,
  Fd,
  File,
  PreopenDirectory,
  WASI,
  wasi as defs,
} from "./vendor/browser_wasi_shim/index.js";

/** Okuma istegini ana is parcacigina bildirir ve yanit gelene kadar Atomics.wait ile uyur. */
class BlockingStdin extends Fd {
  constructor(shared, beforeWait) {
    super();
    this.control = new Int32Array(shared, 0, 2); // [hazir mi, bayt sayisi]
    this.bytes = new Uint8Array(shared, 8);
    this.pending = new Uint8Array();
    this.beforeWait = beforeWait;
  }

  fd_fdstat_get() {
    const fdstat = new defs.Fdstat(defs.FILETYPE_CHARACTER_DEVICE, 0);
    fdstat.fs_rights_base = BigInt(defs.RIGHTS_FD_READ);
    return { ret: 0, fdstat };
  }

  fd_filestat_get() {
    return { ret: 0, filestat: new defs.Filestat(0n, defs.FILETYPE_CHARACTER_DEVICE, 0n) };
  }

  fd_read(size) {
    if (size > 0 && this.pending.length === 0) {
      this.beforeWait();
      Atomics.store(this.control, 0, 0);
      postMessage({ type: "stdin" });
      Atomics.wait(this.control, 0, 0);
      this.pending = this.bytes.slice(0, this.control[1]); // 0 bayt = dosya sonu (EOF)
    }
    const data = this.pending.subarray(0, size);
    this.pending = this.pending.subarray(size);
    return { ret: 0, data };
  }
}

// Kalici depoda dosyalar "a/b.txt", klasorler "a/b/" anahtariyla tutulur.
function buildTree(files) {
  const root = new Directory(new Map());
  for (const [path, data] of files) {
    const parts = path.split("/");
    const name = parts.pop();
    let dir = root;
    for (const part of parts) {
      if (!dir.contents.has(part)) {
        const child = new Directory(new Map());
        child.parent = dir;
        dir.contents.set(part, child);
      }
      dir = dir.contents.get(part);
    }
    if (name) dir.contents.set(name, new File(data));
  }
  return root;
}

function* walk(dir, prefix = "") {
  for (const [name, entry] of dir.contents) {
    if (entry instanceof Directory) {
      yield [`${prefix}${name}/`, new Uint8Array()];
      yield* walk(entry, `${prefix}${name}/`);
    } else {
      yield [prefix + name, entry.data];
    }
  }
}

const sameBytes = (a, b) => a.length === b.length && a.every((byte, i) => byte === b[i]);

/** Son bildirimden beri degisen dosyalari ana is parcacigina yollar. */
function createFileSync(root, initial) {
  let saved = new Map(initial);
  return () => {
    const current = new Map();
    const put = [];
    for (const [path, data] of walk(root)) {
      const old = saved.get(path);
      if (old && sameBytes(old, data)) {
        current.set(path, old);
      } else {
        const copy = data.slice();
        current.set(path, copy);
        put.push([path, copy]);
      }
    }
    const remove = [...saved.keys()].filter((path) => !current.has(path));
    saved = current;
    if (put.length || remove.length) postMessage({ type: "files", put, remove });
  };
}

const CHANGES_FILES = [
  "fd_allocate", "fd_filestat_set_size", "fd_pwrite", "path_create_directory", "path_link",
  "path_open", "path_remove_directory", "path_rename", "path_unlink_file",
];
const SYNC_POINTS = ["fd_close", "fd_sync", "fd_datasync"];

async function run({ shared, files }) {
  const root = buildTree(files);
  const syncFiles = createFileSync(root, files);
  let dirty = false;
  const flush = () => {
    if (dirty) syncFiles();
    dirty = false;
  };

  const output = (stream) =>
    new ConsoleStdout((data) => postMessage({ type: "output", stream, data }));
  const wasi = new WASI(["program"], [], [
    new BlockingStdin(shared, flush),
    output("stdout"),
    output("stderr"),
    new PreopenDirectory("/", root.contents),
  ]);

  const imports = { ...wasi.wasiImport };
  const after = (name, action) => {
    const original = imports[name];
    imports[name] = (...args) => {
      const result = original(...args);
      action(...args);
      return result;
    };
  };
  for (const name of CHANGES_FILES) after(name, () => (dirty = true));
  after("fd_write", (fd) => (dirty ||= fd > 2));
  for (const name of SYNC_POINTS) after(name, flush);

  const { instance } = await WebAssembly.instantiateStreaming(
    fetch(new URL("./program.wasm", import.meta.url)),
    { wasi_snapshot_preview1: imports },
  );
  try {
    return wasi.start(instance);
  } finally {
    flush();
  }
}

addEventListener("message", async ({ data }) => {
  try {
    postMessage({ type: "exit", code: await run(data) });
  } catch (err) {
    postMessage({ type: "crash", message: String(err) });
  }
});
