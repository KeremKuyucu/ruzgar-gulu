// Programin dosyalarini IndexedDB'de saklar: anahtar = yol, deger = Uint8Array.
const STORE = "files";

const done = (request, event = "onsuccess") =>
  new Promise((resolve, reject) => {
    request[event] = () => resolve(request.result);
    request.onerror = request.onabort = () => reject(request.error);
  });

function open() {
  const request = indexedDB.open("wasi-files", 1);
  request.onupgradeneeded = () => request.result.createObjectStore(STORE);
  return done(request);
}

let db;

export async function loadFiles() {
  db = await open();
  const store = db.transaction(STORE).objectStore(STORE);
  const [keys, values] = await Promise.all([done(store.getAllKeys()), done(store.getAll())]);
  return new Map(keys.map((key, i) => [key, values[i]]));
}

export async function saveChanges(put, remove) {
  if (!db) throw new Error("IndexedDB acilamadi");
  const tx = db.transaction(STORE, "readwrite");
  const store = tx.objectStore(STORE);
  for (const path of remove) store.delete(path);
  for (const [path, data] of put) store.put(data, path);
  await done(tx, "oncomplete");
}
