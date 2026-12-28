// Yerel sunucu: basliklari vercel.json'dan okur; src/, include/ ve web/ degisince yeniden derler.
import { watch } from "node:fs";
import { readFile } from "node:fs/promises";
import { createServer } from "node:http";
import path from "node:path";
import { build, DIST, ROOT } from "./build.mjs";

const TYPES = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".wasm": "application/wasm",
};

const config = JSON.parse(await readFile(path.join(ROOT, "vercel.json"), "utf8"));
const headers = Object.fromEntries(config.headers.flatMap((h) => h.headers).map((h) => [h.key, h.value]));

await build();

let timer;
let queue = Promise.resolve();
for (const dir of ["src", "include", "web"]) {
  watch(path.join(ROOT, dir), { recursive: true }, () => {
    clearTimeout(timer);
    timer = setTimeout(() => {
      queue = queue.then(build).catch((err) => console.error(err.message));
    }, 150);
  });
}

const port = Number(process.env.PORT) || 3000;
createServer(async (req, res) => {
  const send = (status, body, type = "text/plain; charset=utf-8") => {
    res.writeHead(status, { ...headers, "Cache-Control": "no-store", "Content-Type": type });
    res.end(body);
  };
  try {
    const { pathname } = new URL(req.url, "http://localhost");
    const file = path.join(DIST, decodeURIComponent(pathname.endsWith("/") ? `${pathname}index.html` : pathname));
    if (!file.startsWith(DIST + path.sep)) return send(404, "404");
    send(200, await readFile(file), TYPES[path.extname(file)] ?? "application/octet-stream");
  } catch {
    send(404, "404");
  }
}).listen(port, "localhost", () => console.log(`http://localhost:${port}`));
