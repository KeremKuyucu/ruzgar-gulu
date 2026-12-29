#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#include "../include/profiles.h"

void varsayilanSonDegerBaslat(AracProfil *s) {
    memset(s, 0, sizeof(AracProfil));
    s->surum = PROFIL_SURUM;
    strcpy(s->ad, "Ozel_Arac");
    strcpy(s->ornekEtiket, "Golf 1.5 TSI");
    s->ortamTipi = ORTAM_KARA;
    s->altTur = ALTTUR_KARA_ICE;
    s->motorTipi = MOTOR_ICTEN_YANMALI;
    s->baslangicKutle = 1340.0;
    s->yukKutlesi = 75.0;
    s->yakitKutlesi = 0.0;
    s->yakitDebisiKgS = 10.0;
    s->ozgulItkiIsp = 320.0;
    s->depoKapasiteLitreVeyaKwh = 50.0;
    s->bsfcMinG_kWh = 235.0;
    s->yakitYogunlukKgL = BENZIN_YOGUNLUK_KG_L;
    s->yakitBirimFiyat = 44.50;

    s->maxGucWatt = 150.0 * PS_TO_WATT;
    s->maxItkiN = 120000.0;
    s->aktarmaVerimi = 0.895;
    s->calkantiKatsayisi = 0.55;
    s->limitHizKmh = 0.0;

    s->cd = 0.275;
    s->referansAlan = 2.19;
    s->clKatsayisi = 0.05;
    s->kanatAciklikOrani = 9.5;
    s->sesHiziMs = 340.3;
    s->yerSurtunmeKatsayisi = 0.02;
    s->islakYuzeyAlani = 45.0;
    s->suHattiBoyuMetre = 14.0;
    s->crr0 = ASFALT_CRR;
    s->sogukLastikBar = REF_LASTIK_BAR;

    s->vagonSayisi = 8;
    s->davisA_N = 4500.0;
    s->davisB_NsM = 45.0;
    s->davisC_Ns2M2 = 4.2;
    s->rayAdhezyonMu = 0.25;
    s->kurpYaricapiM = 0.0;
    s->maglevTepeSuruklemeN = 18000.0;
    s->maglevGecisHiziMs = 15.0;

    s->akiskanYogunlugu = NSA_HAVA_YOGUNLUGU;
    s->ortamSicaklikC = 15.0;
    s->ortamRakimM = 0.0;
    s->yercekimi = NKA_YERCEKIMI;
    s->egimYuzde = 0.0;
    s->ruzgarKmh = 0.0;

    s->sanzimanAktif = 1;
    s->vitesSayisi = 7;
    s->vitesOranlari[0] = 3.76;
    s->vitesOranlari[1] = 2.27;
    s->vitesOranlari[2] = 1.53;
    s->vitesOranlari[3] = 1.12;
    s->vitesOranlari[4] = 0.90;
    s->vitesOranlari[5] = 0.76;
    s->vitesOranlari[6] = 0.62;
    s->diferansiyelOrani = 3.65;
    s->temelYukluYaricap = 0.309;
    s->boylamsalKaymaOrani = 0.008;
    s->rolantiRpm = 900.0;
    s->launchRpm = 0.0;
    s->maxTorkNm = 250.0;
    s->torkBaslangicRpm = 1500.0;
    s->torkBitisRpm = 3500.0;
    s->maxGucRpm = 5000.0;
    s->kesiciRpm = 6200.0;
    s->redlineDropOrani = 0.04;
    s->vitesGecisSuresi = 0.08;
    s->turboDolumSuresi = 0.35;

    s->cekisAktif = 1;
    s->cekisTipi = 1;
    s->surtunmeMu = 0.90;
    s->onAgirlikOrani = 0.60;
    s->cogYukseklik = 0.54;
    s->dingilMesafesi = 2.63;
    s->lastikHizEndeksiKmh = 270.0;
    s->maxFrenKuvvetiN = 14000.0;
    s->frenTepkiSuresi = 0.0;
    s->brakeFadeKatsayisi = 0.00003;
}

/* Elektrikli ve agir araclarin enerji degerleri. Eski .prof kayitlarinda bu alanlar
 * kullanilmadigi icin benzinli otomobil degerleriyle duruyordu; yogunluktan taninir. */
static void enerjiDegerleriniTamamla(AracProfil *p) {
    if (p->ortamTipi != ORTAM_KARA || p->yakitYogunlukKgL != BENZIN_YOGUNLUK_KG_L) return;
    if (p->altTur == ALTTUR_KARA_EV) {
        p->depoKapasiteLitreVeyaKwh = 75.0; p->bsfcMinG_kWh = 0.0; p->yakitYogunlukKgL = 0.0;
    } else if (p->altTur == ALTTUR_KARA_AGIR) {
        p->depoKapasiteLitreVeyaKwh = 600.0; p->bsfcMinG_kWh = 190.0; p->yakitYogunlukKgL = DIZEL_YOGUNLUK_KG_L;
    }
}

void ortamVeAltTurSablonuAyarla(AracProfil *p, int ortamSecim, int altTurSecim) {
    varsayilanSonDegerBaslat(p);
    p->ortamTipi = ortamSecim;
    p->altTur = altTurSecim;

    if (ortamSecim == ORTAM_KARA) {
        if (altTurSecim == ALTTUR_KARA_EV) {
            strcpy(p->ornekEtiket, "Ortalama Elektrikli SUV/Sedan");
            p->motorTipi = MOTOR_ELEKTRIKLI;
            p->baslangicKutle = 1850.0; p->maxGucWatt = 220.0 * KW_TO_WATT; p->maxTorkNm = 420.0;
            p->aktarmaVerimi = 0.945; p->cd = 0.24; p->referansAlan = 2.35;
            p->torkBaslangicRpm = 0.0; p->torkBitisRpm = 5000.0; p->maxGucRpm = 8000.0; p->kesiciRpm = 15000.0;
            p->vitesSayisi = 1; p->vitesOranlari[0] = 1.0; p->diferansiyelOrani = 9.0;
            p->vitesGecisSuresi = 0.0; p->cekisTipi = 2; p->surtunmeMu = 0.95;
        } else if (altTurSecim == ALTTUR_KARA_AGIR) {
            strcpy(p->ornekEtiket, "Ortalama Cekici / Kamyon");
            p->motorTipi = MOTOR_ICTEN_YANMALI;
            p->baslangicKutle = 18000.0; p->yukKutlesi = 12000.0;
            p->maxGucWatt = 480.0 * HP_TO_WATT; p->maxTorkNm = 2300.0;
            p->cd = 0.62; p->referansAlan = 8.5; p->crr0 = 0.008;
            p->torkBaslangicRpm = 1000.0; p->torkBitisRpm = 1450.0; p->maxGucRpm = 1800.0; p->kesiciRpm = 2200.0;
            p->vitesSayisi = 10; p->diferansiyelOrani = 3.08; p->temelYukluYaricap = 0.51;
            p->cekisTipi = 2; p->maxFrenKuvvetiN = 120000.0;
        } else {
            strcpy(p->ornekEtiket, "Ortalama Binek Otomobil");
            p->motorTipi = MOTOR_ICTEN_YANMALI;
        }
        enerjiDegerleriniTamamla(p);
        return;
    }

    if (ortamSecim == ORTAM_HAVA) {
        p->sanzimanAktif = 0; p->cekisAktif = 0;
        if (altTurSecim == ALTTUR_HAVA_PERV) {
            strcpy(p->ornekEtiket, "Ortalama Pervaneli IHA / Ucagi");
            p->motorTipi = MOTOR_PERVANE_SAFT;
            p->baslangicKutle = 700.0; p->yukKutlesi = 0.0;
            p->maxGucWatt = 100.0 * HP_TO_WATT; p->aktarmaVerimi = 0.82;
            p->cd = 0.032; p->referansAlan = 8.5; p->kanatAciklikOrani = 16.0;
            p->yerSurtunmeKatsayisi = 0.025; p->maxFrenKuvvetiN = 3500.0;
        } else if (altTurSecim == ALTTUR_HAVA_ROKET) {
            strcpy(p->ornekEtiket, "Ortalama Atmosferik Roket");
            p->motorTipi = MOTOR_ROKET;
            p->baslangicKutle = 25000.0; p->yukKutlesi = 0.0; p->yakitKutlesi = 19000.0;
            p->maxItkiN = 450000.0; p->ozgulItkiIsp = 290.0; p->aktarmaVerimi = 1.0;
            p->cd = 0.18; p->referansAlan = 2.2; p->kanatAciklikOrani = 0.0;
            p->egimYuzde = 100.0;
        } else {
            strcpy(p->ornekEtiket, "Ortalama Yolcu / Jet Ucagi");
            p->motorTipi = MOTOR_JET_TURBOFAN;
            p->baslangicKutle = 70000.0; p->yukKutlesi = 0.0;
            p->maxItkiN = 240000.0; p->aktarmaVerimi = 1.0;
            p->cd = 0.024; p->referansAlan = 122.0; p->kanatAciklikOrani = 9.5;
            p->yerSurtunmeKatsayisi = 0.02; p->maxFrenKuvvetiN = 280000.0;
        }
        return;
    }

    if (ortamSecim == ORTAM_RAY) {
        p->sanzimanAktif = 0; p->cekisAktif = 0;
        if (altTurSecim == ALTTUR_RAY_MAGLEV) {
            strcpy(p->ornekEtiket, "Ortalama Maglev Tren");
            p->motorTipi = MOTOR_MAGLEV;
            p->baslangicKutle = 310000.0; p->yukKutlesi = 25000.0;
            p->maxGucWatt = 24000.0 * KW_TO_WATT; p->maxItkiN = 280000.0;
            p->cd = 0.21; p->referansAlan = 11.5; p->maxFrenKuvvetiN = 500000.0;
        } else if (altTurSecim == ALTTUR_RAY_YUK) {
            strcpy(p->ornekEtiket, "Ortalama Dizel Yuk Treni");
            p->motorTipi = MOTOR_ICTEN_YANMALI;
            p->baslangicKutle = 1200000.0; p->yukKutlesi = 0.0;
            p->maxGucWatt = 2400.0 * KW_TO_WATT; p->maxItkiN = 380000.0;
            p->davisA_N = 14500.0; p->davisB_NsM = 120.0; p->davisC_Ns2M2 = 12.5;
            p->rayAdhezyonMu = 0.30; p->onAgirlikOrani = 0.15; p->maxFrenKuvvetiN = 650000.0;
        } else {
            strcpy(p->ornekEtiket, "Ortalama YHT Elektrikli Tren");
            p->motorTipi = MOTOR_ELEKTRIKLI;
            p->baslangicKutle = 460000.0; p->yukKutlesi = 35000.0;
            p->maxGucWatt = 8000.0 * KW_TO_WATT; p->maxItkiN = 310000.0;
            p->aktarmaVerimi = 0.93; p->maxFrenKuvvetiN = 420000.0;
        }
        return;
    }

    if (ortamSecim == ORTAM_DENIZ_USTU) {
        strcpy(p->ornekEtiket, "Ortalama Su Ustu Tekne / Yat");
        p->motorTipi = MOTOR_PERVANE_SAFT;
        p->sanzimanAktif = 0; p->cekisAktif = 0; p->akiskanYogunlugu = 1025.0;
        p->baslangicKutle = 8500.0; p->yukKutlesi = 0.0;
        p->maxGucWatt = 600.0 * KW_TO_WATT; p->aktarmaVerimi = 0.65;
        p->cd = 0.65; p->referansAlan = 14.0; p->maxFrenKuvvetiN = 35000.0;
        return;
    }

    if (ortamSecim == ORTAM_DENIZ_ALTI) {
        strcpy(p->ornekEtiket, "Ortalama Su Alti Araci");
        p->motorTipi = MOTOR_PERVANE_SAFT;
        p->sanzimanAktif = 0; p->cekisAktif = 0; p->akiskanYogunlugu = 1025.0;
        p->baslangicKutle = 1400.0; p->yukKutlesi = 0.0;
        p->maxGucWatt = 350.0 * KW_TO_WATT; p->aktarmaVerimi = 0.78;
        p->cd = 0.12; p->referansAlan = 0.22; p->maxFrenKuvvetiN = 40000.0;
        return;
    }

    if (ortamSecim == ORTAM_UZAY) {
        p->sanzimanAktif = 0; p->cekisAktif = 0; p->akiskanYogunlugu = 0.0; p->yercekimi = 0.0;
        if (altTurSecim == ALTTUR_UZAY_IYON) {
            strcpy(p->ornekEtiket, "Ortalama Derin Uzay Iyon Uydusu");
            p->motorTipi = MOTOR_IYON_UZAY;
            p->baslangicKutle = 1200.0; p->yukKutlesi = 0.0; p->yakitKutlesi = 450.0;
            p->maxItkiN = 2.5; p->ozgulItkiIsp = 3200.0;
        } else {
            strcpy(p->ornekEtiket, "Ortalama Yorunge Roketi");
            p->motorTipi = MOTOR_ROKET;
            p->baslangicKutle = 110000.0; p->yukKutlesi = 0.0; p->yakitKutlesi = 98000.0;
            p->maxItkiN = 981000.0; p->ozgulItkiIsp = 348.0;
        }
    }
}

void oturumBaslat(void) {
    FILE *fp;
    AracProfil tmp;
    memset(&gOturum, 0, sizeof(OturumDurumu));
    gOturum.katsayilar.oswaldVerimi = 0.82;
    gOturum.katsayilar.fadeTabanCarpani = 0.78;
    gOturum.katsayilar.lastikBasincArtisBar = 0.35;
    gOturum.katsayilar.ekSuKutlesiOrani = 0.08;
    gOturum.katsayilar.rejeneratifFrenVerimi = 0.65;
    gOturum.timeoutSaniye = VARSAYILAN_TIMEOUT_SN;
    gOturum.rngDurum = (unsigned int)time(NULL);

    varsayilanSonDegerBaslat(&gOturum.sonDeger);
    fp = fopen(SON_DEGER_DOSYA, "rb");
    if (fp != NULL) {
        if (fread(&tmp, sizeof(AracProfil), 1, fp) == 1 &&
            tmp.surum == PROFIL_SURUM && isfinite(tmp.baslangicKutle) && tmp.baslangicKutle > 0.0) {
            gOturum.sonDeger = tmp;
        }
        fclose(fp);
    }
    kutuphaneBaslat();
}

void sonDegerKaydet(const AracProfil *p) {
    FILE *fp = fopen(SON_DEGER_DOSYA, "wb");
    if (fp == NULL) return;
    fwrite(p, sizeof(AracProfil), 1, fp);
    fclose(fp);
}

void kutuphaneyeEkle(const AracProfil *p) {
    if (gOturum.hazirSayisi < MAX_HAZIR_PROFIL) {
        gOturum.hazirKutuphane[gOturum.hazirSayisi++] = *p;
    }
}

void kutuphaneBaslat(void) {
    AracProfil a;
    FILE *fp;
    char satir[128];

    gOturum.hazirSayisi = 0;

    /* 1. KARA -> ICE: VW Golf 1.5 TSI */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_KARA, ALTTUR_KARA_ICE);
    strcpy(a.ad, "VW Golf 1.5 TSI (150 PS)");
    kutuphaneyeEkle(&a);

    /* 2. KARA -> ICE: Fiat Egea 1.4 Fire */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_KARA, ALTTUR_KARA_ICE);
    strcpy(a.ad, "Fiat Egea 1.4 Fire (95 PS)");
    a.baslangicKutle = 1230.0; a.maxGucWatt = 95.0 * PS_TO_WATT; a.maxTorkNm = 127.0;
    a.torkBaslangicRpm = 3500.0; a.torkBitisRpm = 4500.0; a.maxGucRpm = 6000.0; a.kesiciRpm = 6500.0;
    a.vitesSayisi = 6; a.cd = 0.29;
    kutuphaneyeEkle(&a);

    /* 3. KARA -> EV: Elektrikli Sedan AWD */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_KARA, ALTTUR_KARA_EV);
    strcpy(a.ad, "Elektrikli Sedan AWD (460 PS)");
    a.maxGucWatt = 340.0 * KW_TO_WATT; a.maxTorkNm = 660.0;
    a.cekisTipi = 3; a.surtunmeMu = 1.02; a.cd = 0.22;
    kutuphaneyeEkle(&a);

    /* 4. KARA -> AGIR: Agir Yuk Cekici Tir */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_KARA, ALTTUR_KARA_AGIR);
    strcpy(a.ad, "Agir Yuk Cekici Tir (480 HP - 30 Ton)");
    kutuphaneyeEkle(&a);

    /* 5. RAY -> YHT: YHT Elektrikli Tren */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_RAY, ALTTUR_RAY_YHT);
    strcpy(a.ad, "Yuksek Hizli Tren YHT (8 Vagon - 8000 kW)");
    kutuphaneyeEkle(&a);

    /* 6. RAY -> MAGLEV: Maglev Manyetik Tren */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_RAY, ALTTUR_RAY_MAGLEV);
    strcpy(a.ad, "Maglev Manyetik Tren (500+ km/sa)");
    kutuphaneyeEkle(&a);

    /* 7. RAY -> YUK: Dizel-Elektrik Yuk Treni */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_RAY, ALTTUR_RAY_YUK);
    strcpy(a.ad, "Dizel-Elektrik Yuk Treni (2400 kW - 1200 Ton)");
    kutuphaneyeEkle(&a);

    /* 8. HAVA -> JET: Yolcu Ucagi */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_HAVA, ALTTUR_HAVA_JET);
    strcpy(a.ad, "Yolcu Ucagi (70 Ton - Cift Jet)");
    kutuphaneyeEkle(&a);

    /* 9. HAVA -> JET: Supersonik Savas Ucagi */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_HAVA, ALTTUR_HAVA_JET);
    strcpy(a.ad, "Savas Ucagi (16 Ton - Art Yakicili Jet)");
    a.baslangicKutle = 16000.0; a.maxItkiN = 130000.0;
    a.cd = 0.021; a.referansAlan = 28.0; a.kanatAciklikOrani = 3.5;
    kutuphaneyeEkle(&a);

    /* 10. HAVA -> PERVANE: Taktik IHA */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_HAVA, ALTTUR_HAVA_PERV);
    strcpy(a.ad, "Taktik IHA (700 kg - 100 HP Pervane)");
    kutuphaneyeEkle(&a);

    /* 11. HAVA -> ROKET: Atmosferik Sondaj Roketi */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_HAVA, ALTTUR_HAVA_ROKET);
    strcpy(a.ad, "Atmosferik Sondaj Roketi (25 Ton)");
    kutuphaneyeEkle(&a);

    /* 12. SU USTU: Motoryat 14m */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_DENIZ_USTU, ALTTUR_SU_USTU);
    strcpy(a.ad, "Motoryat 14m (600 kW Cift Makine)");
    kutuphaneyeEkle(&a);

    /* 13. SU ALTI: Otonom Denizalti / Torpido */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_DENIZ_ALTI, ALTTUR_SU_ALTI);
    strcpy(a.ad, "Su Alti Araci / Torpido (350 kW)");
    kutuphaneyeEkle(&a);

    /* 14. UZAY -> ROKET: Yorunge Roketi */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_UZAY, ALTTUR_UZAY_ROKET);
    strcpy(a.ad, "Yorunge Roketi (110 Ton - Vakum Isp 348s)");
    a.yakitDebisiKgS = a.maxItkiN / (a.ozgulItkiIsp * NKA_YERCEKIMI);
    kutuphaneyeEkle(&a);

    /* 15. UZAY -> IYON: Derin Uzay Iyon Itkili Uydu */
    ortamVeAltTurSablonuAyarla(&a, ORTAM_UZAY, ALTTUR_UZAY_IYON);
    strcpy(a.ad, "Derin Uzay Iyon Uydusu (1200 kg - Isp 3200s)");
    a.yakitDebisiKgS = a.maxItkiN / (a.ozgulItkiIsp * NKA_YERCEKIMI);
    kutuphaneyeEkle(&a);

    fp = fopen(PROFIL_LISTE_DOSYA, "r");
    if (fp != NULL) {
        while (fgets(satir, sizeof(satir), fp)) {
            int len = (int)strlen(satir);
            while (len > 0 && (satir[len - 1] == '\n' || satir[len - 1] == '\r')) satir[--len] = '\0';
            if (len > 0 && gOturum.hazirSayisi < MAX_HAZIR_PROFIL) {
                FILE *pf = fopen(satir, "rb");
                if (pf != NULL) {
                    if (fread(&a, sizeof(AracProfil), 1, pf) == 1 && a.surum == PROFIL_SURUM) {
                        enerjiDegerleriniTamamla(&a);
                        kutuphaneyeEkle(&a);
                    }
                    fclose(pf);
                }
            }
        }
        fclose(fp);
    }
}

void kullaniciProfiliKutuphaneyeKaydet(const AracProfil *p) {
    char dosyaAdi[96];
    FILE *pf, *lf;
    int i, j = 0;

    for (i = 0; p->ad[i] != '\0' && j < 40; i++) {
        if (isalnum((unsigned char)p->ad[i])) dosyaAdi[j++] = p->ad[i];
        else dosyaAdi[j++] = '_';
    }
    dosyaAdi[j] = '\0';
    strcat(dosyaAdi, ".prof");

    pf = fopen(dosyaAdi, "wb");
    if (pf == NULL) return;
    fwrite(p, sizeof(AracProfil), 1, pf);
    fclose(pf);

    lf = fopen(PROFIL_LISTE_DOSYA, "a");
    if (lf != NULL) {
        fprintf(lf, "%s\n", dosyaAdi);
        fclose(lf);
    }
    kutuphaneyeEkle(p);
    printf(RENK_YANIT "   [KAYDEDILDI] '%s' %s hazir profil listesine eklendi!\n" RENK_SIFIRLA, p->ad, SISTEM_ADI);
}

int profilKaydetTxt(const AracProfil *p, const char *dosya) {
    FILE *fp = fopen(dosya, "w");
    int i;
    if (fp == NULL) return 0;

    fprintf(fp, "sistem=%s\n", SISTEM_ADI);
    fprintf(fp, "surum=%s\n", SISTEM_SURUM);
    fprintf(fp, "profilSurum=%d\n", PROFIL_SURUM);
    fprintf(fp, "ad=%s\n", p->ad);
    fprintf(fp, "ortamTipi=%d\n", p->ortamTipi);
    fprintf(fp, "altTur=%d\n", p->altTur);
    fprintf(fp, "motorTipi=%d\n", p->motorTipi);
    fprintf(fp, "baslangicKutle=%.6f\n", p->baslangicKutle);
    fprintf(fp, "yukKutlesi=%.6f\n", p->yukKutlesi);
    fprintf(fp, "maxGucWatt=%.6f\n", p->maxGucWatt);
    fprintf(fp, "maxItkiN=%.6f\n", p->maxItkiN);
    fprintf(fp, "cd=%.6f\n", p->cd);
    fprintf(fp, "referansAlan=%.6f\n", p->referansAlan);
    fprintf(fp, "surtunmeMu=%.6f\n", p->surtunmeMu);
    fprintf(fp, "maxFrenKuvvetiN=%.6f\n", p->maxFrenKuvvetiN);
    fprintf(fp, "depoKapasiteLitreVeyaKwh=%.6f\n", p->depoKapasiteLitreVeyaKwh);
    fprintf(fp, "bsfcMinG_kWh=%.6f\n", p->bsfcMinG_kWh);
    fprintf(fp, "yakitYogunlukKgL=%.6f\n", p->yakitYogunlukKgL);
    for (i = 0; i < p->vitesSayisi && i < MAX_VITES; i++) {
        fprintf(fp, "vites_%d=%.6f\n", i + 1, p->vitesOranlari[i]);
    }
    fclose(fp);
    return 1;
}
