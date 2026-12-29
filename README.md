# Rüzgar Gülü (`v0.1.0`)

**Rüzgar Gülü**, C dilinde geliştirilmiş modüler bir çoklu ortam araç kinematiği, son hız ($V_{max}$), hızlanma ve frenleme simülasyon motorudur.

## Desteklenen Ortamlar ve Alt Türler

* **Kara:** Benzin/Dizel Otomobil, Elektrikli Otomobil, Kamyon/Çekici
  (sabit hızda yakıt/elektrik tüketimi, menzil, CO2 ve viraj tutunma sınırı dahil)
* **Hava:** Jet Uçağı, Pervaneli Uçak/İHA, Atmosferik Roket
* **Ray / Tren:** Elektrikli YHT, Maglev Manyetik Tren, Dizel Yük Treni (Davis direnç denklemi ve kurp direnci dahil)
* **Su:** Su Üstü Tekne/Yat (Reynolds & Froude dalga direnci), Su Altı Denizaltı/Torpido
* **Uzay:** Kimyasal Yörünge Roketi, Derin Uzay İyon Uydusu (Tsiolkovsky $\Delta v$ hesabı)

## Proje Yapısı

```text
ruzgar_gulu_v0_1_0/
├── include/
│   ├── types.h       # Sabitler, veri yapilari ve enum tanimlari
│   ├── io_utils.h    # Girdi okuma, birim donusumu, renkli konsol ve log
│   ├── physics.h     # Atmosfer, direnc, tork, lastik ve itki modelleri
│   ├── solver.h      # Vmax cozucu, RK4 hizlanma ve fren simulasyonu
│   ├── profiles.h    # Hazir kutuphane ve dosya kayit/yukleme
│   └── ui.h          # Menuler, soru akislari ve raporlama
├── src/
│   ├── main.c
│   ├── io_utils.c
│   ├── physics.c
│   ├── solver.c
│   ├── profiles.c
│   └── ui.c
├── web/              # Tarayici arayuzu ve genel WASI koprusu
├── scripts/          # Web derlemesi ve gelistirme sunucusu
├── package.json
├── vercel.json
├── Makefile
├── build_windows.bat
├── .gitignore
├── LICENSE
└── README.md
```

## Derleme ve Çalıştırma

### Linux / macOS / MSYS2
```bash
make
./ruzgar_gulu
```

### Windows (MinGW-w64 GCC)
`build_windows.bat` dosyasına çift tıklayabilir veya terminalden çalıştırabilirsiniz:
```cmd
gcc -std=c99 -O2 -Wall -Wextra -Iinclude src/*.c -lm -o ruzgar_gulu.exe
ruzgar_gulu.exe
```

### Web (WebAssembly)
Program tarayıcıda da çalışır; yalnızca Node.js (20+) gerekir. Zig derleyicisi ilk derlemede PyPI'dan iner, SHA256'sı doğrulanır ve `node_modules/.cache` altında saklanır.
```bash
npm install
npm run dev     # http://localhost:3000, kaynak değişince yeniden derler
npm run build   # dist/ klasörünü üretir
```

* `src/` altındaki tüm `.c` dosyaları (alt klasörler dahil) otomatik derlenir; dosya eklemek veya değiştirmek için `web/` içindeki JS'e dokunmak gerekmez.
* Programın yazdığı dosyalar tarayıcıda (IndexedDB) saklanır, **Dosyalar** düğmesinden indirilebilir.
* Vercel ayarları `vercel.json` içindedir. SharedArrayBuffer için gereken COOP/COEP başlıkları oradan gelir; `npm run dev` de aynı başlıkları kullanır.
* Web sürümünde log saatleri UTC'dir ve Linux/macOS'taki gibi 75 sn zaman aşımı uygulanmaz.

## Hızlı Kısayollar
* **`O` veya `Enter`:** İlgili araç türünün ortalama/örnek değerini girer.
* **`ATLA000000`:** Mevcut bölümün kalan tüm sorularını ortalama değerlerle doldurur.
* **`E000000`:** Yedek alıp programdan güvenli çıkış yapar.
