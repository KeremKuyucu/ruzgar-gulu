// src/ altindaki tum .c dosyalarini (alt klasorler dahil) bulup dist/ icine derler.
import { spawnSync } from "node:child_process";
import { cpSync, mkdirSync, readdirSync, rmSync, statSync } from "node:fs";
import { dirname, extname, join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { ensureZig } from "./zig.mjs";

export const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..");
const CACHE = join(ROOT, "node_modules", ".cache");
const SHIM = join(ROOT, "node_modules", "@bjorn3", "browser_wasi_shim");
export const DIST = join(ROOT, "dist");

const findC = (dir) =>
  readdirSync(join(ROOT, dir), { recursive: true })
    .filter((file) => extname(file) === ".c")
    .map((file) => join(dir, file))
    .sort();

export async function build() {
  const zig = await ensureZig(CACHE);
  const sources = [...findC("src"), ...findC("web")];
  const wasm = join(CACHE, "program.wasm");

  console.log(`Derleniyor:\n  ${sources.join("\n  ")}`);
  const result = spawnSync(
    zig,
    [
      "cc", "-target", "wasm32-wasi",
      "-std=c99", "-O2", "-Wall", "-Wextra", "-Iinclude", "-s",
      // Linux'taki varsayilan yigin boyutu; wasm varsayilani cok daha kucuk.
      "-Wl,-z,stack-size=8388608",
      // clock() ve signal() kullanan yeni dosyalar da derlenebilsin.
      "-D_WASI_EMULATED_PROCESS_CLOCKS", "-D_WASI_EMULATED_SIGNAL",
      ...sources,
      "-lm", "-lwasi-emulated-process-clocks", "-lwasi-emulated-signal",
      "-o", wasm,
    ],
    {
      cwd: ROOT,
      stdio: "inherit",
      env: {
        ...process.env,
        ZIG_GLOBAL_CACHE_DIR: join(CACHE, "zig"),
        ZIG_LOCAL_CACHE_DIR: join(CACHE, "zig"),
      },
    },
  );
  if (result.error) throw result.error;
  if (result.status !== 0) throw new Error("C derlemesi basarisiz.");

  // dist/ yalnizca derleme basariliysa yenilenir.
  rmSync(DIST, { recursive: true, force: true });
  mkdirSync(DIST);
  cpSync(join(ROOT, "web"), DIST, { recursive: true, filter: (file) => extname(file) !== ".c" });
  cpSync(join(SHIM, "dist"), join(DIST, "wasi"), {
    recursive: true,
    filter: (file) => extname(file) !== ".tsbuildinfo",
  });
  cpSync(join(SHIM, "LICENSE-MIT"), join(DIST, "wasi", "LICENSE-MIT"));
  cpSync(wasm, join(DIST, "program.wasm"));
  console.log(`Hazir: dist/program.wasm (${Math.round(statSync(wasm).size / 1024)} KB)`);
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  await build().catch((error) => {
    console.error(`\n[HATA] ${error.message}`);
    process.exit(1);
  });
}
