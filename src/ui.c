#include <stdio.h>
#include <math.h>

#include "../include/ui.h"
#include "../include/io_utils.h"
#include "../include/physics.h"
#include "../include/solver.h"
#include "../include/profiles.h"

void bilgiRehberiGoster(void) {
    printf(RENK_BASLIK "\n==================================================================\n");
    printf("  [%s %s] KULLANIM KILAVUZU VE KISAYOL TUSLARI\n", SISTEM_ADI, SISTEM_SURUM);
    printf("==================================================================\n" RENK_SIFIRLA);
    printf(RENK_YANIT "  1. ORTAM VE ALT ARAC TURU SECIMI:\n" RENK_BILGI);
    printf("     - Once ortami (Kara, Hava, Ray, Su, Uzay), sonra alt arac turunu\n");
    printf("       (orn. Hava -> Jet Ucagi / Pervaneli IHA / Roket) secersiniz.\n");
    printf("     - Sectiginiz alt ture ozel hazir araclar ve ortalama degerler\n");
    printf("       otomatik olarak yuklenir; kod ezberlemenize gerek kalmaz.\n\n");

    printf(RENK_YANIT "  2. 'O' TUSU VE COKLU ORNEK BAS HARFLERI:\n" RENK_BILGI);
    printf("     - Tekil sorularda 'O' (veya Enter) tusuna basarsaniz secili\n");
    printf("       arac turunun ORNEK / ORTALAMA degeri otomatik girilir.\n");
    printf("     - Birden cok kosul iceren sorularda (orn. K:Kuru, I:Islak, B:Buzlu)\n");
    printf("       kosulun BAS HARFINI yazarak o degeri secersiniz; 'O' tusu ise\n");
    printf("       ortalama standart degeri girer.\n\n");

    printf(RENK_YANIT "  3. HIZLI GECIS VE ACIL CIKIS KODLARI:\n" RENK_BILGI);
    printf("     - ATLA000000 : Bulundugunuz bolumdeki kalan tum sorulari secili\n");
    printf("                    aracin ortalama degerleriyle doldurup hesaplar.\n");
    printf("     - E000000    : Programi guvenle kapatir ve yedek dosyasi alir.\n");
    printf("     - 75 sn Kural: Bir soruya 75 sn cevap verilmezse ortalama degerle\n");
    printf("                    otomatik devam edilir.\n");
    printf(RENK_BASLIK "==================================================================\n" RENK_SIFIRLA);
}

const char *ortamAdiGetir(int ortamTipi) {
    if (ortamTipi == ORTAM_KARA) return "Kara";
    if (ortamTipi == ORTAM_HAVA) return "Hava";
    if (ortamTipi == ORTAM_RAY) return "Ray / Tren";
    if (ortamTipi == ORTAM_DENIZ_USTU) return "Su Ustu";
    if (ortamTipi == ORTAM_DENIZ_ALTI) return "Su Alti";
    if (ortamTipi == ORTAM_UZAY) return "Uzay";
    return "Bilinmeyen";
}

const char *altTurAdiGetir(int ortamTipi, int altTur) {
    if (ortamTipi == ORTAM_KARA) {
        if (altTur == ALTTUR_KARA_EV) return "Elektrikli Otomobil";
        if (altTur == ALTTUR_KARA_AGIR) return "Kamyon / Cekici";
        return "Benzin / Dizel Otomobil";
    }
    if (ortamTipi == ORTAM_HAVA) {
        if (altTur == ALTTUR_HAVA_PERV) return "Pervaneli Ucagi / IHA";
        if (altTur == ALTTUR_HAVA_ROKET) return "Atmosferik Roket";
        return "Jet Ucagi";
    }
    if (ortamTipi == ORTAM_RAY) {
        if (altTur == ALTTUR_RAY_MAGLEV) return "Maglev Manyetik Tren";
        if (altTur == ALTTUR_RAY_YUK) return "Dizel Yuk Treni";
        return "Elektrikli YHT Tren";
    }
    if (ortamTipi == ORTAM_DENIZ_USTU) return "Su Ustu Tekne / Yat";
    if (ortamTipi == ORTAM_DENIZ_ALTI) return "Su Alti Denizalti / Torpido";
    if (ortamTipi == ORTAM_UZAY) {
        if (altTur == ALTTUR_UZAY_IYON) return "Iyon Itkili Uydu";
        return "Kimyasal Yorunge Roketi";
    }
    return "Genel Arac";
}

int altTurSecimiYap(int *ortamSecim) {
    int altSec = 1;
    if (*ortamSecim == ORTAM_KARA) {
        altSec = okuIntOrnek("Kara arac turu ([1] Benzin/Dizel Otomobil, [2] Elektrikli Arac, [3] Kamyon/Cekici)",
                             1, "Benzin/Dizel", 1, 3, "1-3 secin.");
    } else if (*ortamSecim == ORTAM_HAVA) {
        altSec = okuIntOrnek("Hava arac turu ([1] Jet Ucagi, [2] Pervaneli/IHA, [3] Atmosferik Roket)",
                             1, "Jet Ucagi", 1, 3, "1-3 secin.");
    } else if (*ortamSecim == ORTAM_RAY) {
        altSec = okuIntOrnek("Ray arac turu ([1] Elektrikli YHT, [2] Maglev Manyetik, [3] Dizel Yuk Treni)",
                             1, "Elektrikli YHT", 1, 3, "1-3 secin.");
    } else if (*ortamSecim == 4) {
        int suSec = okuIntOrnek("Su arac turu ([1] Su Ustu Tekne/Yat, [2] Su Alti Denizalti/Torpido)",
                                1, "Su Ustu", 1, 2, "1 veya 2 secin.");
        if (suSec == 2) {
            *ortamSecim = ORTAM_DENIZ_ALTI;
            altSec = ALTTUR_SU_ALTI;
        } else {
            *ortamSecim = ORTAM_DENIZ_USTU;
            altSec = ALTTUR_SU_USTU;
        }
    } else if (*ortamSecim == 5) {
        *ortamSecim = ORTAM_UZAY;
        altSec = okuIntOrnek("Uzay arac turu ([1] Kimyasal Yorunge Roketi, [2] Derin Uzay Iyon Uydusu)",
                             1, "Yorunge Roketi", 1, 2, "1 veya 2 secin.");
    }
    return altSec;
}

void modBazliProfilDoldur(AracProfil *p, int modSecim, int ortamSecim, int altTurSecim) {
    int gucBirim, i;
    double gucCarpan, girilenGuc;

    CokluOrnekSecenek zeminSecenekleri[3] = {
        {'K', "Kuru Asfalt", 0.90},
        {'I', "Islak Zemin", 0.60},
        {'B', "Buzlu Zemin", 0.15}
    };
    CokluOrnekSecenek basincSecenekleri[3] = {
        {'D', "Dusuk", 2.00},
        {'S', "Standart", 2.40},
        {'Y', "Yuklu", 2.80}
    };
    CokluOrnekSecenek rayZeminSecenekleri[3] = {
        {'K', "Kuru Ray", 0.28},
        {'I', "Islak Ray", 0.16},
        {'B', "Buzlu Ray", 0.08}
    };
    CokluOrnekSecenek ruzgarSecenekleri[3] = {
        {'D', "Durgun", 0.0},
        {'H', "Hafif Karsi", 20.0},
        {'S', "Sert Karsi", 50.0}
    };

    ortamVeAltTurSablonuAyarla(p, ortamSecim, altTurSecim);
    gOturum.atlaAktif = 0;

    printf(RENK_BASLIK "\n--- [%s %s | %s -> %s | %s MOD] ---\n" RENK_SIFIRLA,
           SISTEM_ADI, SISTEM_SURUM,
           ortamAdiGetir(ortamSecim), altTurAdiGetir(ortamSecim, altTurSecim),
           (modSecim == MOD_BASIT) ? "BASIT" : ((modSecim == MOD_ORTA) ? "ORTA" : "MANUEL"));
    printf(RENK_BILGI "   (Ipucu: Ornek icin 'O' tusuna, tumunu ortalama gecmek icin 'ATLA000000' yazin)\n" RENK_SIFIRLA);

    if (ortamSecim == ORTAM_KARA) {
        p->baslangicKutle = okuVOrnek("Bos arac agirligi (kg)", p->baslangicKutle, p->ornekEtiket, 10.0, SAYISAL_UST_SINIR, 0, "Gecersiz agirlik.");
        gucBirim = okuIntOrnek("Guc birimi ([1] Beygir/PS, [2] HP, [3] kW)", (altTurSecim == ALTTUR_KARA_EV) ? 3 : 1, "Birim", 1, 3, "1-3 secin.");
        gucCarpan = (gucBirim == 1) ? PS_TO_WATT : ((gucBirim == 2) ? HP_TO_WATT : KW_TO_WATT);
        girilenGuc = okuVOrnek("Motor gucu", p->maxGucWatt / gucCarpan, p->ornekEtiket, 1.0, SAYISAL_UST_SINIR, 0, "Gecersiz guc.");
        p->maxGucWatt = girilenGuc * gucCarpan;
        p->cd = okuVOrnek("Ruzgar direnci katsayisi (Cd)", p->cd, p->ornekEtiket, 0.05, 3.0, 1, "Gecersiz Cd.");

        if (modSecim == MOD_BASIT) {
            p->sanzimanAktif = 0;
            return;
        }

        p->yukKutlesi = okuVOrnek("Surucu ve yuk agirligi (kg)", p->yukKutlesi, "Ortalama yuk", 0.0, SAYISAL_UST_SINIR, 1, "Gecersiz yuk.");
        p->referansAlan = okuVOrnek("On yuzey alani (m^2)", p->referansAlan, p->ornekEtiket, 0.1, 50.0, 0, "Gecersiz alan.");
        p->sogukLastikBar = okuVCokluOrnek("Lastik basinci (bar/psi)", p->sogukLastikBar, basincSecenekleri, 3, 1.0, 9.0, 1, "Gecersiz basinc.");
        p->limitHizKmh = okuVOrnek("Elektronik hiz siniri (km/sa, yoksa 0)", 0.0, "Limitorsuz", 0.0, 1000.0, 1, "Gecersiz limit.");
        p->egimYuzde = okuVOrnek("Yol egimi (%, yokus +, inis -)", 0.0, "Duz yol", -50.0, 50.0, 1, "Gecersiz egim.");
        p->ruzgarKmh = okuVCokluOrnek("Karsidan esen ruzgar (km/sa)", 0.0, ruzgarSecenekleri, 3, -300.0, 300.0, 1, "Gecersiz ruzgar.");

        if (modSecim == MOD_ORTA) {
            p->sanzimanAktif = 0;
            return;
        }

        p->sanzimanAktif = 1;
        p->maxTorkNm = okuVOrnek("En yuksek motor torku (Nm)", p->maxTorkNm, p->ornekEtiket, 1.0, SAYISAL_UST_SINIR, 0, "Gecersiz tork.");
        p->kesiciRpm = okuVOrnek("Devir kesici siniri (Redline RPM)", p->kesiciRpm, p->ornekEtiket, 1000.0, 25000.0, 1, "Gecersiz devir.");
        p->vitesSayisi = okuIntOrnek("Vites sayisi (1-10)", p->vitesSayisi, p->ornekEtiket, 1, MAX_VITES, "1-10 girin.");
        for (i = 0; i < p->vitesSayisi; i++) {
            char soru[64];
            snprintf(soru, sizeof(soru), "  %d. vites orani", i + 1);
            p->vitesOranlari[i] = okuVOrnek(soru, p->vitesOranlari[i], "Ortalama oran", 0.05, 30.0, 0, "Gecersiz oran.");
        }
        p->diferansiyelOrani = okuVOrnek("Son disli (diferansiyel) orani", p->diferansiyelOrani, p->ornekEtiket, 0.1, 30.0, 0, "Gecersiz oran.");
        p->temelYukluYaricap = (okuLastikOrnek("Lastik olcusu", p->temelYukluYaricap * 2.0 / 0.975) * 0.5) * 0.975;
        p->surtunmeMu = okuVCokluOrnek("Zemin tutus seviyesi (mu)", p->surtunmeMu, zeminSecenekleri, 3, 0.05, 2.5, 1, "Gecersiz mu.");
        p->cekisTipi = okuIntOrnek("Cekis ([1] Ondan Cekis, [2] Arkadan Itis, [3] 4x4)", p->cekisTipi, "Cekis tipi", 1, 3, "1-3 secin.");
        p->maxFrenKuvvetiN = okuVOrnek("Fren sistemi gucu (Newton)", p->maxFrenKuvvetiN, p->ornekEtiket, 500.0, SAYISAL_UST_SINIR, 0, "Gecersiz fren.");
        if (altTurSecim == ALTTUR_KARA_EV) {
            p->depoKapasiteLitreVeyaKwh = okuVOrnek("Kullanilabilir batarya kapasitesi (kWh)", p->depoKapasiteLitreVeyaKwh, p->ornekEtiket, 0.1, 5000.0, 1, "Gecersiz kapasite.");
        } else {
            if (altTurSecim == ALTTUR_KARA_ICE &&
                okuIntOrnek("Yakit turu ([1] Benzin, [2] Dizel)", 1, "Benzin", 1, 2, "1 veya 2 secin.") == 2) {
                p->yakitYogunlukKgL = DIZEL_YOGUNLUK_KG_L;
                p->bsfcMinG_kWh = 205.0;
            }
            p->depoKapasiteLitreVeyaKwh = okuVOrnek("Yakit deposu (litre)", p->depoKapasiteLitreVeyaKwh, p->ornekEtiket, 1.0, 5000.0, 1, "Gecersiz depo.");
            p->bsfcMinG_kWh = okuVOrnek("En dusuk ozgul yakit tuketimi - BSFC (g/kWh)", p->bsfcMinG_kWh, p->ornekEtiket, 100.0, 1000.0, 1, "Gecersiz BSFC.");
        }
        return;
    }

    if (ortamSecim == ORTAM_RAY) {
        p->baslangicKutle = okuVOrnek("Toplam tren agirligi (kg)", p->baslangicKutle, p->ornekEtiket, 1000.0, SAYISAL_UST_SINIR, 0, "Gecersiz kutle.");
        girilenGuc = okuVOrnek("Toplam cer motoru gucu (kW)", p->maxGucWatt / KW_TO_WATT, p->ornekEtiket, 10.0, SAYISAL_UST_SINIR, 0, "Gecersiz guc.");
        p->maxGucWatt = girilenGuc * KW_TO_WATT;

        if (modSecim >= MOD_ORTA) {
            p->egimYuzde = okuVOrnek("Hat egimi (% olarak)", 0.0, "Duz hat", -15.0, 15.0, 1, "Gecersiz egim.");
            p->ruzgarKmh = okuVCokluOrnek("Karsi ruzgar hizi (km/sa)", 0.0, ruzgarSecenekleri, 3, -250.0, 250.0, 1, "Gecersiz ruzgar.");
            p->kurpYaricapiM = okuVOrnek("Viraj (kurp) yaricapi (metre, duz hat 0)", 0.0, "Duz hat", 0.0, 50000.0, 1, "Gecersiz yaricap.");
        }
        if (modSecim == MOD_MANUEL) {
            p->maxItkiN = okuVOrnek("Maksimum kalkis cekis kuvveti (Newton)", p->maxItkiN, p->ornekEtiket, 1000.0, SAYISAL_UST_SINIR, 0, "Gecersiz itki.");
            if (altTurSecim != ALTTUR_RAY_MAGLEV) {
                p->rayAdhezyonMu = okuVCokluOrnek("Ray-tekerlek tutunmasi (mu)", p->rayAdhezyonMu, rayZeminSecenekleri, 3, 0.05, 0.60, 1, "Gecersiz katsayi.");
                p->davisC_Ns2M2 = okuVOrnek("Tren aerodinamik katsayisi (Davis C)", p->davisC_Ns2M2, p->ornekEtiket, 0.5, 50.0, 1, "Gecersiz deger.");
            } else {
                p->maglevTepeSuruklemeN = okuVOrnek("Manyetik kalkis suruklenme kuvveti (N)", p->maglevTepeSuruklemeN, "Maglev hat", 0.0, 200000.0, 1, "Gecersiz deger.");
            }
            p->maxFrenKuvvetiN = okuVOrnek("Fren sistemi gucu (Newton)", p->maxFrenKuvvetiN, p->ornekEtiket, 5000.0, SAYISAL_UST_SINIR, 0, "Gecersiz fren.");
        }
        return;
    }

    if (ortamSecim == ORTAM_HAVA) {
        p->baslangicKutle = okuVOrnek("Kalkis agirligi (kg)", p->baslangicKutle, p->ornekEtiket, 1.0, SAYISAL_UST_SINIR, 0, "Gecersiz kutle.");
        if (p->motorTipi == MOTOR_PERVANE_SAFT) {
            girilenGuc = okuVOrnek("Motor gucu (HP)", p->maxGucWatt / HP_TO_WATT, p->ornekEtiket, 1.0, SAYISAL_UST_SINIR, 0, "Gecersiz guc.");
            p->maxGucWatt = girilenGuc * HP_TO_WATT;
        } else {
            p->maxItkiN = okuVOrnek("Motor itme kuvveti (Newton)", p->maxItkiN, p->ornekEtiket, 10.0, SAYISAL_UST_SINIR, 0, "Gecersiz itki.");
        }
        if (modSecim >= MOD_ORTA) {
            double rakim = okuVOrnek("Ucus yuksekligi (metre)", 0.0, "Deniz seviyesi", 0.0, 80000.0, 1, "Gecersiz yukseklik.");
            double sicaklik = okuVOrnek("Hava sicakligi (C)", (rakim > 5000.0) ? -45.0 : 15.0, "Standart gun", -90.0, 55.0, 1, "Gecersiz sicaklik.");
            double basinc = 101325.0 * pow(1.0 - (0.0065 * rakim) / 288.15, 5.25588);
            if (basinc < 10.0) basinc = 10.0;
            p->akiskanYogunlugu = atmosferHavaYogunluguHesapla(sicaklik, basinc, 20.0);
            p->sesHiziMs = 20.05 * sqrt(sicaklik + 273.15);
        }
        if (modSecim == MOD_MANUEL) {
            p->cd = okuVOrnek("Hava surtunme katsayisi (Cd)", p->cd, p->ornekEtiket, 0.005, 2.0, 1, "Gecersiz Cd.");
            p->referansAlan = okuVOrnek("Kanat / Govde alani (m^2)", p->referansAlan, p->ornekEtiket, 0.1, 2000.0, 0, "Gecersiz alan.");
            if (altTurSecim != ALTTUR_HAVA_ROKET) {
                p->kanatAciklikOrani = okuVOrnek("Kanat aciklik orani (AR)", p->kanatAciklikOrani, p->ornekEtiket, 1.0, 40.0, 1, "Gecersiz AR.");
            }
        }
        return;
    }

    if (ortamSecim == ORTAM_DENIZ_USTU || ortamSecim == ORTAM_DENIZ_ALTI) {
        p->baslangicKutle = okuVOrnek("Tekne / Denizalti agirligi (kg)", p->baslangicKutle, p->ornekEtiket, 10.0, SAYISAL_UST_SINIR, 0, "Gecersiz agirlik.");
        girilenGuc = okuVOrnek("Makine gucu (kW)", p->maxGucWatt / KW_TO_WATT, p->ornekEtiket, 1.0, SAYISAL_UST_SINIR, 0, "Gecersiz guc.");
        p->maxGucWatt = girilenGuc * KW_TO_WATT;
        if (modSecim >= MOD_ORTA) {
            p->ruzgarKmh = okuVCokluOrnek("Karsi akinti / ruzgar hizi (km/sa)", 0.0, ruzgarSecenekleri, 3, -100.0, 100.0, 1, "Gecersiz hiz.");
            p->aktarmaVerimi = okuVOrnek("Pervane verimi (0.40 - 0.90)", p->aktarmaVerimi, p->ornekEtiket, 0.2, 0.95, 1, "Gecersiz verim.");
        }
        if (modSecim == MOD_MANUEL) {
            p->cd = okuVOrnek("Su direnc katsayisi (Cd)", p->cd, p->ornekEtiket, 0.02, 2.5, 1, "Gecersiz Cd.");
            p->referansAlan = okuVOrnek("Su alti kesit alani (m^2)", p->referansAlan, p->ornekEtiket, 0.05, 500.0, 0, "Gecersiz alan.");
        }
        return;
    }

    if (ortamSecim == ORTAM_UZAY) {
        p->baslangicKutle = okuVOrnek("Toplam kalkis kutlesi (Yakit dahil, kg)", p->baslangicKutle, p->ornekEtiket, 1.0, SAYISAL_UST_SINIR, 0, "Gecersiz kutle.");
        p->yakitKutlesi = okuVOrnek("Yakit kutlesi (kg)", p->yakitKutlesi, p->ornekEtiket, 0.0, p->baslangicKutle * 0.98, 1, "Gecersiz yakit.");
        p->maxItkiN = okuVOrnek("Motor itki kuvveti (Newton)", p->maxItkiN, p->ornekEtiket, 0.001, SAYISAL_UST_SINIR, 0, "Gecersiz itki.");
        p->ozgulItkiIsp = okuVOrnek("Ozgul Itki - Isp (saniye)", p->ozgulItkiIsp, p->ornekEtiket, 50.0, 20000.0, 1, "Gecersiz Isp.");
        if (modSecim == MOD_MANUEL) {
            p->yercekimi = okuVOrnek("Yercekimi kaybi ivmesi (m/s^2, yorungede 0)", 0.0, "Yorunge ucusunda 0", 0.0, 30.0, 1, "Gecersiz ivme.");
        }
    }
}

static void tuketimVeVirajYazdir(const AracProfil *arac, double sonHizKmh) {
    double hizlar[2] = {90.0, 120.0};
    int elektrikli = (arac->motorTipi == MOTOR_ELEKTRIKLI);
    int adet = 2, i;
    double virajMs;

    if (arac->altTur == ALTTUR_KARA_AGIR) {
        hizlar[0] = 80.0;
        adet = 1;
    }
    for (i = 0; i < adet; i++) {
        TuketimSonuc tRes;
        if (hizlar[i] > sonHizKmh + 1e-6) {
            if (i > 0 || sonHizKmh < 1.0) break;
            hizlar[0] = sonHizKmh;  /* Yavas arac: tuketimi son hizinda goster */
            adet = 1;
        }
        tRes = tuketimHesapla(arac, hizlar[i]);
        if (tRes.miktar100Km <= 0.0) {
            printf("  Sabit %3.0f km/sa Tuketimi                 : Guc gerekmiyor (inis / arka ruzgar)\n", hizlar[i]);
        } else if (elektrikli) {
            printf("  Sabit %3.0f km/sa Tuketimi                 : %.1f kWh/100 km (Menzil: %.0f km)\n",
                   hizlar[i], tRes.miktar100Km, tRes.menzilKm);
        } else {
            printf("  Sabit %3.0f km/sa Tuketimi                 : %.1f L/100 km (Menzil: %.0f km | CO2: %.0f g/km)\n",
                   hizlar[i], tRes.miktar100Km, tRes.menzilKm, tRes.co2GKm);
        }
    }

    virajMs = virajHiziHesapla(arac, VIRAJ_YARICAP_M);
    if (virajMs > 0.0) {
        printf("  %.0f m Yaricapli Virajda Tutunma Siniri   : %.0f km/sa%s\n", VIRAJ_YARICAP_M, virajMs * 3.6,
               (arac->altTur == ALTTUR_KARA_AGIR) ? " (devrilme siniri daha dusuk olabilir)" : "");
    }
}

void tamHesaplaVeRaporla(AracProfil *arac, int gorevNo, int toplamGorev, int veriNo) {
    VmaxSonuc vRes;
    ZamanSerisiSonuc zRes;
    FrenSonuc fRes;
    double simSure = 45.0;
    double dt = 0.02;

    if (arac->ortamTipi == ORTAM_RAY) {
        simSure = (arac->baslangicKutle > 800000.0) ? 600.0 : 240.0;
    } else if (arac->ortamTipi == ORTAM_HAVA) {
        simSure = 150.0;
    } else if (arac->ortamTipi == ORTAM_DENIZ_USTU || arac->ortamTipi == ORTAM_DENIZ_ALTI) {
        simSure = 120.0;
    } else if (arac->ortamTipi == ORTAM_UZAY) {
        if (arac->motorTipi == MOTOR_IYON_UZAY) {
            simSure = 86400.0;
            dt = 1.0;
        } else {
            simSure = 600.0;
        }
    }

    vRes = vmaxCoz(arac, 1.0);
    hizlanmaSimulasyonu(arac, simSure, dt, &zRes);

    printf(RENK_BASLIK "\n==================================================================\n");
    printf("  [%s %s] GOREV [%d / %d] (Veri No: %d) | %s\n",
           SISTEM_ADI, SISTEM_SURUM, gorevNo, toplamGorev, veriNo, arac->ad);
    printf("  Kategori: %s -> %s\n", ortamAdiGetir(arac->ortamTipi), altTurAdiGetir(arac->ortamTipi, arac->altTur));
    printf("==================================================================\n" RENK_SIFIRLA);

    if (arac->ortamTipi == ORTAM_UZAY) {
        printf(RENK_YANIT "  Toplam Hiz Kazanci (Tsiolkovsky Delta-V) : %.2f m/s (%.1f km/sa)\n",
               vRes.nihaiHizMs, vRes.nihaiHizMs * 3.6);
        printf("  %.0f sn Sonunda Ulasilan Hiz             : %.2f m/s (%.1f km/sa)\n",
               simSure, zRes.ulasilanSonHizKmh / 3.6, zRes.ulasilanSonHizKmh);
        printf("  En Yuksek Ivme                           : %.2f G\n", zRes.maxIvmeG);
        printf("  Alinan Toplam Yol                        : %.2f km\n" RENK_SIFIRLA, zRes.alinanToplamMesafeM / 1000.0);
        return;
    }

    printf(RENK_YANIT "  En Yuksek Hiz (Son Hiz)                  : %.2f km/sa (%.1f m/s | %.1f knot)\n",
           vRes.nihaiHizMs * 3.6, vRes.nihaiHizMs, vRes.nihaiHizMs * 1.94384);
    printf("  En Yuksek Kalkis Ivmesi                  : %.2f G\n", zRes.maxIvmeG);

    if (zRes.sure0_60Kmh > 0.0)
        printf("  0 - 60 km/sa Hizlanma                    : %.2f saniye\n", zRes.sure0_60Kmh);
    if (zRes.sure0_100Kmh > 0.0)
        printf("  0 - 100 km/sa Hizlanma                   : %.2f saniye\n", zRes.sure0_100Kmh);
    if (zRes.sure0_200Kmh > 0.0)
        printf("  0 - 200 km/sa Hizlanma                   : %.2f saniye\n", zRes.sure0_200Kmh);
    if (zRes.sure100_200Kmh > 0.0)
        printf("  100 - 200 km/sa Ara Hizlanma             : %.2f saniye\n", zRes.sure100_200Kmh);
    if (zRes.sure0_300Kmh > 0.0)
        printf("  0 - 300 km/sa Hizlanma                   : %.2f saniye\n", zRes.sure0_300Kmh);
    if (zRes.sure0_400m > 0.0)
        printf("  0 - 400 Metre Suresi                     : %.2f saniye (Cikis: %.1f km/sa)\n",
               zRes.sure0_400m, zRes.hiz400mKmh);
    if (zRes.sure0_1000m > 0.0)
        printf("  0 - 1000 Metre Suresi                    : %.2f saniye (Cikis: %.1f km/sa)\n",
               zRes.sure0_1000m, zRes.hiz1000mKmh);
    if (zRes.sureKalkisS > 0.0)
        printf("  Ucak Yerden Kalkis (Liftoff)             : %.2f saniye (Pist: %.0f m | %.0f km/sa)\n",
               zRes.sureKalkisS, zRes.mesafeKalkisM, zRes.hizKalkisKmh);

    if (arac->ortamTipi == ORTAM_KARA || arac->ortamTipi == ORTAM_RAY) {
        double frenBas = (vRes.nihaiHizMs * 3.6 >= 100.0) ? 100.0 : (vRes.nihaiHizMs * 3.6 * 0.8);
        if (frenBas > 10.0) {
            fRes = frenSimulasyonu(arac, frenBas, 0.0);
            printf("  %.0f -> 0 km/sa Fren Durma Mesafesi        : %.2f metre (%.2f sn | %.2f G)\n",
                   frenBas, fRes.frenMesafesiM, fRes.frenSuresiS, fRes.ortalamaYavaslamaG);
        }
    }
    if (arac->ortamTipi == ORTAM_KARA) tuketimVeVirajYazdir(arac, vRes.nihaiHizMs * 3.6);
    printf(RENK_SIFIRLA "------------------------------------------------------------------\n");
}
