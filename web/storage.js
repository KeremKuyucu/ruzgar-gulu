// Programin dosyalarini IndexedDB'de saklar: yol -> Uint8Array.
const STORE = "files";

const done = (request, event = "onsuccess") =>
  new Promise((resolve, reject) => {
    request[event] = () => resolve(request.result);
    request.onerror = request.onabort = () => reject(request.error);
  });

export async function openStorage() {
  const request = indexedDB.open("wasi-files", 1);
  request.onupgradeneeded = () => request.result.createObjectStore(STORE);
  const db = await done(request);

  return {
    async load() {
      const store = db.transaction(STORE).objectStore(STORE);
      const [paths, contents] = await Promise.all([done(store.getAllKeys()), done(store.getAll())]);
      return new Map(paths.map((path, i) => [path, contents[i]]));
    },
    save(changed, removed) {
      const transaction = db.transaction(STORE, "readwrite");
      const store = transaction.objectStore(STORE);
      for (const [path, data] of changed) store.put(data, path);
      for (const path of removed) store.delete(path);
      return done(transaction, "oncomplete");
    },
  };
}
