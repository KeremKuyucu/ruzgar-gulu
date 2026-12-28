// dist/ klasorunu vercel.json'daki basliklarla sunar; kaynak degisince yeniden derler.
import { createReadStream, readFileSync, statSync, watch } from "node:fs";
import { createServer } from "node:http";
import { extname, join, normalize, sep } from "node:path";
import { build, DIST, ROOT } from "./build.mjs";

const PORT = Number(process.env.PORT) || 3000;
const TYPES = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".wasm": "application/wasm",
};

const vercel = JSON.parse(readFileSync(join(ROOT, "vercel.json"), "utf8"));
const headers = Object.fromEntries(
  vercel.headers.flatMap((rule) => rule.headers).map(({ key, value }) => [key, value]),
);

const tryBuild = () => build().catch((error) => console.error(`\n[HATA] ${error.message}`));
await tryBuild();

createServer((request, response) => {
  const fail = (status) => response.writeHead(status, headers).end(String(status));
  let file;
  try {
    const path = decodeURIComponent(new URL(request.url, "http://localhost").pathname);
    file = normalize(join(DIST, path.endsWith("/") ? `${path}index.html` : path));
  } catch {
    return fail(400);
  }
  if (!file.startsWith(DIST + sep)) return fail(404);
  if (!statSync(file, { throwIfNoEntry: false })?.isFile()) return fail(404);

  response.writeHead(200, {
    ...headers,
    "Content-Type": TYPES[extname(file)] ?? "application/octet-stream",
    "Cache-Control": "no-store",
  });
  createReadStream(file).pipe(response);
}).listen(PORT, "localhost", () => console.log(`\nhttp://localhost:${PORT}\n`));

let timer;
let queue = Promise.resolve();
for (const dir of ["src", "include", "web"]) {
  watch(join(ROOT, dir), { recursive: true }, () => {
    clearTimeout(timer);
    timer = setTimeout(() => {
      queue = queue.then(tryBuild);
    }, 200);
  });
}
