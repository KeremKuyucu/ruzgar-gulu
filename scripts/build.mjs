// src/ altindaki tum .c dosyalarini bulur, WASM'a derler ve dist/ klasorunu hazirlar.
import { spawnSync } from "node:child_process";
import { cp, mkdir, readdir, rm } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { ensureZig } from "./zig.mjs";

export const ROOT = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
export const DIST = path.join(ROOT, "dist");
const CACHE = path.join(ROOT, "node_modules", ".cache", "wasm-build");
const SHIM = path.dirname(fileURLToPath(import.meta.resolve("@bjorn3/browser_wasi_shim")));

async function findC(dir) {
  const entries = await readdir(path.join(ROOT, dir), { recursive: true });
  return entries.filter((f) => f.endsWith(".c")).sort().map((f) => path.join(dir, f));
}

export async function build() {
  const started = Date.now();
  const programSources = await findC("src");
  if (programSources.length === 0) throw new Error("src/ altinda .c dosyasi yok");
  const sources = [...programSources, ...(await findC("web"))];

  const zig = await ensureZig(CACHE);
  const wasm = path.join(CACHE, "program.wasm");
  console.log(`Derleniyor: ${sources.join(" ")}`);
  const result = spawnSync(
    zig,
    [
      "cc", "-target", "wasm32-wasi",
      "-std=c99", "-O2", "-s", "-Wall", "-Wextra", "-Iinclude",
      ...sources, "-lm", "-o", wasm,
    ],
    {
      cwd: ROOT,
      stdio: "inherit",
      env: {
        ...process.env,
        ZIG_GLOBAL_CACHE_DIR: path.join(CACHE, "zig-global"),
        ZIG_LOCAL_CACHE_DIR: path.join(CACHE, "zig-local"),
      },
    },
  );
  if (result.error) throw result.error;
  if (result.status !== 0) throw new Error(`zig cc basarisiz (kod ${result.status ?? result.signal})`);

  // dist/ yalnizca derleme basariliysa yenilenir.
  await rm(DIST, { recursive: true, force: true });
  await mkdir(DIST);
  await cp(path.join(ROOT, "web"), DIST, { recursive: true, filter: (f) => !f.endsWith(".c") });
  await cp(wasm, path.join(DIST, "program.wasm"));
  const vendor = path.join(DIST, "vendor", "browser_wasi_shim");
  await cp(SHIM, vendor, { recursive: true, filter: (f) => f === SHIM || f.endsWith(".js") });
  await cp(path.join(SHIM, "..", "LICENSE-MIT"), path.join(vendor, "LICENSE-MIT"));
  console.log(`dist/ hazir (${((Date.now() - started) / 1000).toFixed(1)} sn)`);
}

if (import.meta.url === pathToFileURL(process.argv[1]).href) {
  try {
    await build();
  } catch (err) {
    console.error(err);
    process.exit(1);
  }
}
