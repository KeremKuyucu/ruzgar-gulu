// Sabitlenmis Zig derleyicisini PyPI wheel'inden kurar.
// SHA256 tutmazsa durur; dogrulanan kopya node_modules/.cache altinda kalir
// (Vercel node_modules'u build'ler arasinda sakladigi icin tekrar inmez).
import { createHash } from "node:crypto";
import { chmodSync, existsSync, mkdirSync, renameSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { inflateRawSync } from "node:zlib";

const VERSION = "0.17.1";
const PYPI = "https://files.pythonhosted.org/packages/";

// Surum degisirse: https://pypi.org/pypi/ziglang/<surum>/json
const WHEELS = {
  "linux-x64": {
    path: "59/e3/2a34676370a11c36b7cd04ffb2439c1089c0530cf4b01408c77cf7f8d9c3/ziglang-0.17.1-py3-none-manylinux_2_12_x86_64.manylinux2010_x86_64.musllinux_1_1_x86_64.whl",
    sha256: "ea6cc5d87b033cf0aedfbc8f9549a908cae6c50ac31f1698188fa48a74524b54",
  },
  "linux-arm64": {
    path: "91/72/bb7c4f098ba3e535fa2ebefd9f26327ba63fb0672562959255cb5dd37aff/ziglang-0.17.1-py3-none-manylinux_2_17_aarch64.manylinux2014_aarch64.musllinux_1_1_aarch64.whl",
    sha256: "b7c5f02fccd40f89b999ee16a1f5ddced56e6182370f8affe494bcf8a28cf07e",
  },
  "win32-x64": {
    path: "c8/6c/2013114fa780f0cf490cdc98bdd5bf7dce706a5dbd86e50ec4132cf7d4b1/ziglang-0.17.1-py3-none-win_amd64.whl",
    sha256: "69c3dfc3aff6a297ec4017aa904782c0e450eb988982d7f675d83edce27526fb",
  },
  "win32-arm64": {
    path: "70/34/a1d775ceaf325b08c3aca909865e057919d0fe1355e2b59081500ef230a1/ziglang-0.17.1-py3-none-win_arm64.whl",
    sha256: "27a8da5f8eaa0e76ebbc7c2594130ed4646c1101ada2ce0aa86fe580c74154b9",
  },
  "darwin-x64": {
    path: "17/f6/f4dfc8cf0e510980fda251a8edf99823b9446f5d7a2a6a24801e55e09c28/ziglang-0.17.1-py3-none-macosx_13_0_x86_64.whl",
    sha256: "4e0b4b9c02b8d0d220e9948010f860b62ff11d96abb39762eca5fa2ef3f7bc97",
  },
  "darwin-arm64": {
    path: "ea/e1/4a9a97324fcf2d292c14a2e0121ea0df86c01d0c307ea24fa35aebaccd15/ziglang-0.17.1-py3-none-macosx_13_0_arm64.whl",
    sha256: "09953b6af7f64168b915180a42774f520f92d86ef6331b28e33915c7e1f0bb23",
  },
};

/** Zip arsivindeki her dosya icin [ad, icerik] uretir. */
function* unzip(zip) {
  const eocd = zip.lastIndexOf(Buffer.from("PK\x05\x06", "latin1"));
  if (eocd < 0) throw new Error("Wheel gecerli bir zip degil.");
  const count = zip.readUInt16LE(eocd + 10);
  let at = zip.readUInt32LE(eocd + 16);
  if (count === 0xffff || at === 0xffffffff) throw new Error("Zip64 wheel desteklenmiyor.");

  for (let i = 0; i < count; i++) {
    const method = zip.readUInt16LE(at + 10);
    const size = zip.readUInt32LE(at + 20);
    const nameLength = zip.readUInt16LE(at + 28);
    const local = zip.readUInt32LE(at + 42);
    const name = zip.toString("utf8", at + 46, at + 46 + nameLength);
    at += 46 + nameLength + zip.readUInt16LE(at + 30) + zip.readUInt16LE(at + 32);
    if (name.endsWith("/")) continue;

    const start = local + 30 + zip.readUInt16LE(local + 26) + zip.readUInt16LE(local + 28);
    const raw = zip.subarray(start, start + size);
    if (method !== 0 && method !== 8) throw new Error(`Bilinmeyen zip yontemi ${method}: ${name}`);
    yield [name, method === 8 ? inflateRawSync(raw) : raw];
  }
}

/** Zig calistirilabilir dosyasinin yolunu dondurur; gerekiyorsa once indirir. */
export async function ensureZig(cacheDir) {
  const platform = `${process.platform}-${process.arch}`;
  const wheel = WHEELS[platform];
  if (!wheel) throw new Error(`ziglang ${VERSION} icin tanimli wheel yok: ${platform}`);

  const target = join(cacheDir, `ziglang-${VERSION}-${platform}`);
  const zig = join(target, "ziglang", process.platform === "win32" ? "zig.exe" : "zig");
  if (existsSync(zig)) return zig;

  console.log(`Zig ${VERSION} (${platform}) PyPI'dan indiriliyor...`);
  const response = await fetch(PYPI + wheel.path);
  if (!response.ok) throw new Error(`Zig indirilemedi: HTTP ${response.status}`);
  const bytes = Buffer.from(await response.arrayBuffer());

  const actual = createHash("sha256").update(bytes).digest("hex");
  if (actual !== wheel.sha256) {
    throw new Error(`Zig SHA256 uyusmuyor!\n  beklenen: ${wheel.sha256}\n  gelen:    ${actual}`);
  }
  console.log("SHA256 dogrulandi, aciliyor...");

  // Gecici klasore acip en sonda tasi: yarim kalan kurulum gecerli sayilmasin.
  const partial = `${target}.partial`;
  rmSync(partial, { recursive: true, force: true });
  const madeDirs = new Set();
  for (const [name, data] of unzip(bytes)) {
    if (!name.startsWith("ziglang/")) continue;
    const file = join(partial, name);
    const dir = dirname(file);
    if (!madeDirs.has(dir)) {
      mkdirSync(dir, { recursive: true });
      madeDirs.add(dir);
    }
    writeFileSync(file, data);
  }
  chmodSync(join(partial, "ziglang", process.platform === "win32" ? "zig.exe" : "zig"), 0o755);
  rmSync(target, { recursive: true, force: true });
  renameSync(partial, target);
  return zig;
}
