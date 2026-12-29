# AGENTS.md

Bu dosya, projede çalışan geliştiriciler ve yapay zekâ ajanları için projenin nasıl işlediğini anlatır. Kullanıcıya dönük tanıtım `README.md` içindedir.

## Proje nedir?

Rüzgar Gülü, C99 ile yazılmış bir konsol programıdır. Kara, hava, ray, su ve uzay araçları için son hız, hızlanma ve frenleme hesaplar. Aynı C kodu iki yerde çalışır:

- **Yerelde:** GCC ile derlenen normal bir konsol programı olarak.
- **Tarayıcıda:** Zig ile WebAssembly'ye derlenip Vercel'de statik site olarak. Canlı adres: https://ruzgar-gulu.vercel.app

Asıl kaynak C kodudur. Web tarafı programı tanımaz, yalnızca ona bir terminal sağlar.

## Kurallar

- `web/` ve `scripts/` içindeki JS'e programa özel hiçbir şey ekleme (menü metni, dosya adı, komut kodu gibi). JS yalnızca genel stdin/stdout/dosya köprüsüdür. Programın adı ve açıklaması yalnızca `web/index.html` içinde geçer.
- `src/` veya `include/` değişince ya da yeni bir `.c` eklenince JS'e dokunmak gerekmemeli. Gerekiyorsa köprüde bir eksik vardır; onu genel biçimde çöz.
- Yalnızca webi ilgilendiren C kodu `src/` yerine `web/` altına konur.
- `dist/` ve `node_modules/` üretilen klasörlerdir, elle düzenlenmez ve commit edilmez.
- C kodundaki konsol metinleri ve yorumlar Türkçe karakter kullanmaz (`Hiz`, `Arac`). Web arayüzü ve belgeler normal Türkçe yazılır.

## Komutlar

| Amaç | Komut |
| --- | --- |
| Web: bağımlılıkları kur | `npm install` |
| Web: geliştirme sunucusu (http://localhost:3000) | `npm run dev` |
| Web: `dist/` üret | `npm run build` |
| Yerel: Linux / macOS / MSYS2 | `make` ve `./ruzgar_gulu` |
| Yerel: Windows | `build_windows.bat` |

`npm run dev`; `src/`, `include/` ve `web/` değişince yeniden derler. Tarayıcıyı elle yenilemek gerekir. Portu değiştirmek için `PORT` ortam değişkenini kullan.

## C programı

| Dosya | Görevi |
| --- | --- |
| `include/types.h` | Sabitler, enum değerleri, `AracProfil` ve sonuç yapıları, global `gOturum` |
| `src/main.c` | Ana menü döngüsü |
| `src/ui.c` | Alt tür seçimi, moda göre sorular, rapor yazdırma |
| `src/io_utils.c` | Girdi okuma, birim dönüşümü, kısayol kodları, log |
| `src/profiles.c` | Araç şablonları, hazır kütüphane, dosyaya kaydetme ve yükleme |
| `src/physics.c` | Hava yoğunluğu, direnç, tork ve itki modelleri |
| `src/solver.c` | Son hız çözücü, hızlanma ve fren simülasyonu, kara araçlarında tüketim ve viraj sınırı |

Akış: `main` → `oturumBaslat` (kayıtları ve hazır araçları yükler) → menü soruları → `AracProfil` doldurulur → `tamHesaplaVeRaporla` → `vmaxCoz`, `hizlanmaSimulasyonu`, `frenSimulasyonu`, kara araçlarında `tuketimHesapla` ve `virajHiziHesapla` → rapor → menüye dönüş.

Program çalışma klasörüne şu dosyaları yazar:

| Dosya | İçerik |
| --- | --- |
| `son_degerler_rg.cfg` | Son kullanılan araç (ikili `AracProfil`) |
| `<ad>.prof` | Kullanıcının kaydettiği araç (ikili `AracProfil`) |
| `kullanici_profilleri_rg.txt` | `.prof` dosyalarının listesi |
| `acil_yedek_rg.txt` | `E000000` ile çıkarken alınan metin yedek |
| `ruzgar_gulu_log.txt` | Oturum günlüğü |

**`AracProfil` değişirse `PROFIL_SURUM` artırılmalıdır.** Yapı dosyaya olduğu gibi yazılır; sürüm artmazsa eski kayıtlar yanlış okunabilir. Bu, sitedeki kullanıcıların tarayıcılarında duran kayıtlar için de geçerlidir. Sürüm artınca eski `.cfg` ve `.prof` kayıtları yok sayılır.

### Yeni `.c` dosyası eklemek

- **Web:** `src/` altına koymak yeterlidir, alt klasörler de taranır.
- **Yerel:** `Makefile` içindeki `SRCS` satırına ve `build_windows.bat` içindeki `gcc` satırına elle eklenmelidir.

### Platform farkları

`satirOkuGeriSayimli`, Windows'ta tuşları `_kbhit` ile okur ve 75 saniye sonra varsayılan değerle devam eder. Diğer platformlarda ve webde düz `fgets` kullanır, zaman aşımı yoktur.

## Web sürümü

```text
index.html + main.js  (ana iş parçacığı)          worker.js  (Web Worker)
  terminal.js   <──── çıktı (postMessage) ──────    program.wasm
  girdi kutusu  ───── SharedArrayBuffer ───────>    fgets burada bekler
  storage.js    <──── değişen dosyalar ─────────    bellekteki dosya sistemi
  (IndexedDB)
```

- **WASI köprüsü:** `@bjorn3/browser_wasi_shim`, C'nin sistem çağrılarını karşılar. Bundler yoktur; paketin dosyaları `dist/wasi/` içine kopyalanır.
- **Girdi:** `fgets` programı durdurur, bu yüzden WASM ayrı bir Worker'da çalışır. Worker "girdi istiyorum" mesajı atıp `Atomics.wait` ile uyur. `main.js` satırı SharedArrayBuffer'a yazıp `Atomics.notify` ile uyandırır.
- **Çıktı:** `web/stdout_unbuffered.c`, `main`'den önce stdout tamponunu kapatır. Bu olmazsa soru ekrana gelmeden program girdi bekleyebilir. Constructor önceliği bilerek 101'dir, çünkü `setvbuf` stdout'a ilk yazmadan önce çağrılmalıdır.
- **Dosyalar:** Program dosyaları bellekte açar. Worker; dosya kapanınca, silinince, adı değişince, girdi beklemeden önce ve çıkışta değişenleri ana iş parçacığına yollar, `storage.js` de IndexedDB'ye yazar. Sayfa açılınca geri yüklenirler. Kayıtlar yalnızca o tarayıcıdadır, sunucuya hiçbir şey gitmez.
- **Terminal:** `terminal.js` ANSI renklerini ve satır içi imleç hareketlerini destekler. Tam ekran terminal uygulamaları (ncurses gibi) desteklenmez.
- **Saat:** WASI'de `localtime` UTC döner, bu yüzden webdeki log saatleri UTC'dir.

### Derleme adımları (`npm run build`)

1. `scripts/zig.mjs`, Zig 0.17.1'i PyPI'daki `ziglang` paketinden indirir. SHA256 tutmazsa derleme durur. Doğrulanan kopya `node_modules/.cache` altında kalır ve sonra yeniden kullanılır.
2. `scripts/build.mjs`, `src/` ve `web/` altındaki tüm `.c` dosyalarını `zig cc -target wasm32-wasi` ile derler.
3. Derleme başarılıysa `dist/` baştan oluşturulur: arayüz dosyaları, WASI köprüsü ve `program.wasm`. Başarısızsa eski `dist/` olduğu gibi kalır.

Zig sürümünü değiştirmek için `scripts/zig.mjs` içindeki `VERSION` ile her platformun `path` ve `sha256` değerlerini birlikte güncelle. Kaynak: `https://pypi.org/pypi/ziglang/<sürüm>/json`.

## Vercel

Site tamamen statiktir; sunucu kodu, veritabanı veya ortam değişkeni yoktur. Ayarlar panelde değil `vercel.json` içindedir:

| Ayar | Değer | Neden |
| --- | --- | --- |
| `framework` | `null` | Hazır bir framework kullanılmıyor |
| `buildCommand` | `npm run build` | Zig'i indirir ve C'yi derler |
| `outputDirectory` | `dist` | Yayınlanan klasör |
| `headers` | COOP `same-origin`, COEP `require-corp` | Tarayıcı SharedArrayBuffer'ı yalnızca bu başlıklarla açar |

Vercel projesi GitHub deposuna bağlıdır:

1. `main`'e push gelince Vercel `npm install` ve `npm run build` çalıştırır.
2. Derleme başarılıysa `dist/` canlıya alınır. C kodu derlenmezse yeni sürüm yayınlanmaz, eski sürüm yayında kalır.
3. `node_modules` derlemeler arasında önbelleğe alındığı için Zig her seferinde yeniden inmez.

Başlıklar kaldırılırsa program açılmaz ve sayfada "SharedArrayBuffer kapalı" uyarısı çıkar. `npm run dev` başlıkları `vercel.json`'dan okur, ayrıca tanımlamak gerekmez. COEP yüzünden başka sitelerden yüklenen görsel, font veya betikler engellenebilir; bu tür dosyaları `web/` içine koy.

## Değişiklikten sonra kontrol

Otomatik test yoktur. En az şunları dene:

1. `npm run build` hatasız ve yeni uyarı vermeden bitmeli.
2. `npm run dev` ile tarayıcıda: hazır modda bir hesap, manuel modda `ATLA000000`, ardından `E000000` ile çıkış.
3. Sayfayı yenile: **Dosyalar** penceresindeki kayıtlar durmalı.
4. Hesaplama kodu değiştiyse sonuçları yerel derlemeyle karşılaştır. Linux/macOS'ta girdi borudan verilebilir: `printf '1\n1\n1\n\n1\n0\n' | ./ruzgar_gulu`. Windows sürümü klavyeyi doğrudan okuduğu için bu yöntem orada çalışmaz.
