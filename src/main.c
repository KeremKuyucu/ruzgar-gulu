#include <stdio.h>

#include "../include/types.h"
#include "../include/io_utils.h"
#include "../include/profiles.h"
#include "../include/ui.h"

OturumDurumu gOturum;

int main(void) {
    int secilen_mod, arac_ortami, secilen_alttur, veri_sayisi;
    int veri_no[MAX_GOREV];
    int i;

    konsolRenkHazirla();
    oturumBaslat();
    oturumLogYaz("BASLATILDI", "Ruzgar Gulu v0.1.0 baslatildi.");

    while (1) {
        gOturum.atlaAktif = 0;

        printf(RENK_BASLIK "\n==================================================================\n");
        printf("  %s (%s) - Programa hos geldiniz.\n", SISTEM_ADI, SISTEM_SURUM);
        printf("  Ornek: O | Tumunu Gec: %s | Cikis: %s | Timeout: %d sn\n",
               ATLA_KODU, ACIL_CIKIS_KODU, gOturum.timeoutSaniye);
        printf("==================================================================\n" RENK_SIFIRLA);

        printf(RENK_BILGI "Mod Secenekleri:\n");
        printf("  [1] Hazir  (Ortam & Alt Ture Gore Kayitli Ornek Araclar)\n");
        printf("  [2] Basit  (Hizli 3-4 Soru)\n");
        printf("  [3] Orta   (Yol, Ruzgar ve Ortam Sartlari Dahil)\n");
        printf("  [4] Manuel (Tam Veri Seti - Vites, Tutus, Fren)\n");
        printf("  [5] Yeni Hazir Profil Olustur ve Kaydet\n");
        printf("  [6] Bilgi ve Kisayollar Rehberi\n");
        printf("  [0] Programdan Cik\n" RENK_SIFIRLA);
        secilen_mod = okuIntOrnek("Mod seciniz (0-6)", 1, "Hazir mod", 0, 6, "0 ile 6 arasi secin.");

        if (secilen_mod == 0) break;
        if (secilen_mod == 6) {
            bilgiRehberiGoster();
            continue;
        }

        printf(RENK_BILGI "\nArac Ortami Secenekleri:\n");
        printf("  [1] Kara (Otomobil, Elektrikli, Kamyon)\n");
        printf("  [2] Hava (Jet Ucagi, Pervaneli IHA, Roket)\n");
        printf("  [3] Ray  (YHT Elektrikli Tren, Maglev, Yuk Treni)\n");
        printf("  [4] Su   (Su Ustu Tekne / Su Alti Denizalti)\n");
        printf("  [5] Uzay (Yorunge Roketi, Iyon Uydusu)\n" RENK_SIFIRLA);
        arac_ortami = okuIntOrnek("Arac ortamini seciniz (1-5)", 1, "Kara", 1, 5, "1 ile 5 arasi secin.");
        secilen_alttur = altTurSecimiYap(&arac_ortami);

        if (secilen_mod == 5) {
            AracProfil yeniProfil;
            modBazliProfilDoldur(&yeniProfil, MOD_MANUEL, arac_ortami, secilen_alttur);
            okuMetinOrnek("Bu yeni profilin adi ne olsun?", "Benim_Ozel_Aracim", yeniProfil.ad, sizeof(yeniProfil.ad));
            kullaniciProfiliKutuphaneyeKaydet(&yeniProfil);
            continue;
        }

        if (secilen_mod == MOD_HAZIR) {
            int k, bulunan = 0, ilkUygun = 1;
            printf(RENK_BASLIK "\n--- [%s -> %s ORNEK ARACLARI] ---\n" RENK_SIFIRLA,
                   ortamAdiGetir(arac_ortami), altTurAdiGetir(arac_ortami, secilen_alttur));
            for (k = 0; k < gOturum.hazirSayisi; k++) {
                if (gOturum.hazirKutuphane[k].ortamTipi == arac_ortami &&
                    gOturum.hazirKutuphane[k].altTur == secilen_alttur) {
                    printf("  Veri No [%2d] -> %s\n", k + 1, gOturum.hazirKutuphane[k].ad);
                    if (bulunan == 0) ilkUygun = k + 1;
                    bulunan++;
                }
            }
            if (bulunan == 0) {
                printf(RENK_BILGI "  (Bu alt tur icin henuz kayitli profil bulunmuyor)\n" RENK_SIFIRLA);
                continue;
            }

            do {
                veri_sayisi = okuIntOrnek("Hesaplanacak veri sayisini giriniz (1-10 arasi)", 1, "1 arac", 1, MAX_GOREV, "1 ile 10 arasi girin.");
            } while (veri_sayisi < 1 || veri_sayisi > 10);

            for (i = 0; i < veri_sayisi; i++) {
                char soru[96];
                int secimNo;
                snprintf(soru, sizeof(soru), "%d. verinin profil numarasini giriniz", i + 1);
                while (1) {
                    secimNo = okuIntOrnek(soru, ilkUygun, "Listeden secin", 1, gOturum.hazirSayisi, "Listede gorunen numarayi girin.");
                    if (gOturum.atlaAktif) {
                        veri_no[i] = ilkUygun;
                        break;
                    }
                    if (gOturum.hazirKutuphane[secimNo - 1].ortamTipi == arac_ortami &&
                        gOturum.hazirKutuphane[secimNo - 1].altTur == secilen_alttur) {
                        veri_no[i] = secimNo;
                        break;
                    }
                    printf(RENK_UYARI "   [UYARI] %d numarali profil secilen (%s -> %s) alt turune ait degil!\n" RENK_SIFIRLA,
                           secimNo, ortamAdiGetir(arac_ortami), altTurAdiGetir(arac_ortami, secilen_alttur));
                }
            }
        } else {
            do {
                veri_sayisi = okuIntOrnek("Hesaplanacak veri sayisini giriniz (1-10 arasi)", 1, "1 arac", 1, MAX_GOREV, "1 ile 10 arasi girin.");
            } while (veri_sayisi < 1 || veri_sayisi > 10);

            for (i = 0; i < veri_sayisi; i++) {
                char soru[96];
                snprintf(soru, sizeof(soru), "%d. verinin numarasini giriniz", i + 1);
                veri_no[i] = okuIntOrnek(soru, i + 1, "Sirali numara", 1, 9999, "Pozitif bir numara girin.");
            }
        }

        for (i = 0; i < veri_sayisi; i++) {
            if (secilen_mod == MOD_HAZIR) {
                int idx = veri_no[i] - 1;
                if (idx >= 0 && idx < gOturum.hazirSayisi) {
                    gOturum.aktifArac = gOturum.hazirKutuphane[idx];
                }
            } else {
                printf(RENK_BASLIK "\n>>> Veri #%d (No: %d) icin degerleri giriniz:\n" RENK_SIFIRLA, i + 1, veri_no[i]);
                modBazliProfilDoldur(&gOturum.aktifArac, secilen_mod, arac_ortami, secilen_alttur);
                snprintf(gOturum.aktifArac.ad, sizeof(gOturum.aktifArac.ad), "%s_%s_Veri_%d",
                         ortamAdiGetir(arac_ortami), altTurAdiGetir(arac_ortami, secilen_alttur), veri_no[i]);
            }

            gOturum.profilHazir = 1;
            gOturum.sonDeger = gOturum.aktifArac;
            sonDegerKaydet(&gOturum.sonDeger);

            tamHesaplaVeRaporla(&gOturum.aktifArac, i + 1, veri_sayisi, veri_no[i]);

            if (i < veri_sayisi - 1) {
                char onay = okuCharOrnek("Sonrakine gecilsin mi? (E/H)", 'E', "EeHh", "E veya H girin.");
                if (onay == 'H' || onay == 'h') {
                    printf(RENK_BILGI "Kalan hesaplamalar iptal edildi.\n" RENK_SIFIRLA);
                    break;
                }
            } else {
                printf(RENK_YANIT "\nTum veriler tamamlandi. Basa donuluyor...\n" RENK_SIFIRLA);
            }
        }
    }

    sonDegerKaydet(&gOturum.sonDeger);
    oturumLogYaz("KAPATILDI", "Ruzgar Gulu v0.1.0 normal sekilde kapatildi.");
    return 0;
}
