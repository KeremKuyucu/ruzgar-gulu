// Zig'i PyPI'daki ziglang wheel'inden indirir, SHA256'sini dogrular ve
// node_modules/.cache altinda saklar (Vercel bu klasoru derlemeler arasinda korur).
import { createHash } from "node:crypto";
import { existsSync } from "node:fs";
import { mkdir, rename, rm, writeFile } from "node:fs/promises";
import path from "node:path";
import { inflateRawSync } from "node:zlib";

const VERSION = "0.17.1";

// Ozetler PyPI'dan alinip buraya sabitlendi; surum yukseltirken URL'lerle birlikte guncelleyin.
const WHEELS = {
  "linux-x64": {
    url: "https://files.pythonhosted.org/packages/59/e3/2a34676370a11c36b7cd04ffb2439c1089c0530cf4b01408c77cf7f8d9c3/ziglang-0.17.1-py3-none-manylinux_2_12_x86_64.manylinux2010_x86_64.musllinux_1_1_x86_64.whl",
    sha256: "ea6cc5d87b033cf0aedfbc8f9549a908cae6c50ac31f1698188fa48a74524b54",
  },
  "linux-arm64": {
    url: "https://files.pythonhosted.org/packages/91/72/bb7c4f098ba3e535fa2ebefd9f26327ba63fb0672562959255cb5dd37aff/ziglang-0.17.1-py3-none-manylinux_2_17_aarch64.manylinux2014_aarch64.musllinux_1_1_aarch64.whl",
    sha256: "b7c5f02fccd40f89b999ee16a1f5ddced56e6182370f8affe494bcf8a28cf07e",
  },
  "darwin-x64": {
    url: "https://files.pythonhosted.org/packages/17/f6/f4dfc8cf0e510980fda251a8edf99823b9446f5d7a2a6a24801e55e09c28/ziglang-0.17.1-py3-none-macosx_13_0_x86_64.whl",
    sha256: "4e0b4b9c02b8d0d220e9948010f860b62ff11d96abb39762eca5fa2ef3f7bc97",
  },
  "darwin-arm64": {
    url: "https://files.pythonhosted.org/packages/ea/e1/4a9a97324fcf2d292c14a2e0121ea0df86c01d0c307ea24fa35aebaccd15/ziglang-0.17.1-py3-none-macosx_13_0_arm64.whl",
    sha256: "09953b6af7f64168b915180a42774f520f92d86ef6331b28e33915c7e1f0bb23",
  },
  "win32-x64": {
    url: "https://files.pythonhosted.org/packages/c8/6c/2013114fa780f0cf490cdc98bdd5bf7dce706a5dbd86e50ec4132cf7d4b1/ziglang-0.17.1-py3-none-win_amd64.whl",
    sha256: "69c3dfc3aff6a297ec4017aa904782c0e450eb988982d7f675d83edce27526fb",
  },
  "win32-arm64": {
    url: "https://files.pythonhosted.org/packages/70/34/a1d775ceaf325b08c3aca909865e057919d0fe1355e2b59081500ef230a1/ziglang-0.17.1-py3-none-win_arm64.whl",
    sha256: "27a8da5f8eaa0e76ebbc7c2594130ed4646c1101ada2ce0aa86fe580c74154b9",
  },
};

async function download(url) {
  for (let attempt = 1; ; attempt++) {
    try {
      const res = await fetch(url);
      if (!res.ok) throw new Error(`HTTP ${res.status}`);
      return Buffer.from(await res.arrayBuffer());
    } catch (err) {
      if (attempt === 3) throw new Error(`Zig indirilemedi: ${url}`, { cause: err });
      await new Promise((r) => setTimeout(r, attempt * 2000));
    }
  }
}

// Wheel duz bir ZIP dosyasidir. Derleme makinesinde unzip/python aramamak icin burada acilir.
async function unzip(zip, target) {
  const eocd = zip.lastIndexOf(Buffer.from([0x50, 0x4b, 5, 6]));
  if (eocd < 0) throw new Error("Gecersiz ZIP dosyasi");
  const count = zip.readUInt16LE(eocd + 10);
  let p = zip.readUInt32LE(eocd + 16);
  if (count === 0xffff || p === 0xffffffff) throw new Error("ZIP64 desteklenmiyor");

  const madeDirs = new Set();
  for (let i = 0; i < count; i++) {
    const method = zip.readUInt16LE(p + 10);
    const packedSize = zip.readUInt32LE(p + 20);
    const nameLength = zip.readUInt16LE(p + 28);
    const mode = (zip.readUInt32LE(p + 38) >>> 16) & 0o777;
    const local = zip.readUInt32LE(p + 42);
    const name = zip.toString("utf8", p + 46, p + 46 + nameLength);
    p += 46 + nameLength + zip.readUInt16LE(p + 30) + zip.readUInt16LE(p + 32);
    if (name.endsWith("/")) continue;

    const file = path.join(target, name);
    if (!file.startsWith(target + path.sep)) throw new Error(`Gecersiz ZIP yolu: ${name}`);
    if (method !== 0 && method !== 8) throw new Error(`Desteklenmeyen ZIP yontemi: ${method}`);

    const start = local + 30 + zip.readUInt16LE(local + 26) + zip.readUInt16LE(local + 28);
    const packed = zip.subarray(start, start + packedSize);
    const dir = path.dirname(file);
    if (!madeDirs.has(dir)) {
      await mkdir(dir, { recursive: true });
      madeDirs.add(dir);
    }
    await writeFile(file, method === 8 ? inflateRawSync(packed) : packed, { mode: mode || 0o644 });
  }
}

/** Zig calistirilabilir dosyasinin yolunu dondurur; onbellekte yoksa indirir. */
export async function ensureZig(cacheDir) {
  const platform = `${process.platform}-${process.arch}`;
  const wheel = WHEELS[platform];
  if (!wheel) throw new Error(`Zig wheel'i tanimli degil: ${platform}`);

  // Ozet klasor adinda oldugundan surum degisince eski onbellek kullanilmaz.
  const home = path.join(cacheDir, `zig-${VERSION}-${platform}-${wheel.sha256.slice(0, 12)}`);
  const exe = path.join(home, "ziglang", process.platform === "win32" ? "zig.exe" : "zig");
  if (existsSync(exe)) return exe;

  console.log(`Zig ${VERSION} (${platform}) indiriliyor...`);
  const data = await download(wheel.url);
  const actual = createHash("sha256").update(data).digest("hex");
  if (actual !== wheel.sha256) {
    throw new Error(`Zig SHA256 uyusmuyor!\n  beklenen: ${wheel.sha256}\n  gelen:    ${actual}`);
  }
  console.log("SHA256 dogrulandi, aciliyor...");

  // Yarida kalan bir acma islemi onbellege gecerli gibi girmesin.
  const partial = `${home}.partial`;
  await rm(partial, { recursive: true, force: true });
  await unzip(data, partial);
  await rm(home, { recursive: true, force: true });
  await rename(partial, home);
  return exe;
}
