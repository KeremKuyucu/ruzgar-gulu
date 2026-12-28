# Rüzgar Gülü (`v0.1.0`)

**Rüzgar Gülü**, C dilinde geliştirilmiş modüler bir çoklu ortam araç kinematiği, son hız ($V_{max}$), hızlanma ve frenleme simülasyon motorudur.

## Desteklenen Ortamlar ve Alt Türler

* **Kara:** Benzin/Dizel Otomobil, Elektrikli Otomobil, Kamyon/Çekici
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
├── web/              # Tarayici arayuzu ve WASM koprusu
├── scripts/          # WASM derleme ve yerel sunucu
├── Makefile
├── build_windows.bat
├── package.json
├── vercel.json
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

### Web (WASM)
Program, C kaynakları değiştirilmeden tarayıcıda da çalışır. Node.js 20+ yeterlidir; Zig ilk derlemede otomatik indirilir (~100 MB) ve `node_modules/.cache` altında saklanır.
```bash
npm install
npm run dev     # http://localhost:3000 - src/, include/ ve web/ değişince yeniden derler
npm run build   # yalnızca dist/ üretir
```
* `src/` altındaki tüm `.c` dosyaları otomatik derlenir; yeni dosya eklemek için başka bir yeri değiştirmek gerekmez.
* `web/` yalnızca genel stdin/stdout/dosya köprüsünü içerir; programın yazdığı dosyalar tarayıcıda (IndexedDB) saklanır ve **Dosyalar** düğmesinden indirilir.
* Aynı anda tek sekmede kullanın: iki sekme aynı dosyaya yazarsa son yazan kazanır.
* Vercel'de depoyu içe aktarmak yeterlidir; ayarlar `vercel.json` içindedir.

## Hızlı Kısayollar
* **`O` veya `Enter`:** İlgili araç türünün ortalama/örnek değerini girer.
* **`ATLA000000`:** Mevcut bölümün kalan tüm sorularını ortalama değerlerle doldurur.
* **`E000000`:** Yedek alıp programdan güvenli çıkış yapar.
