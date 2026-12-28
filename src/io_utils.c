#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#ifdef _WIN32
  #include <windows.h>
  #include <conio.h>
#endif

#include "../include/io_utils.h"
#include "../include/profiles.h"

void konsolRenkHazirla(void) {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &dwMode)) {
        dwMode |= 0x0004;
        SetConsoleMode(hOut, dwMode);
    }
#endif
}

void hataVerVeKapat(const char *mesaj) {
    printf(RENK_UYARI "\n[HATA] %s\n%s (%s) kapatildi.\n" RENK_SIFIRLA, mesaj, SISTEM_ADI, SISTEM_SURUM);
    exit(1);
}

void oturumLogYaz(const char *islem, const char *detay) {
    FILE *fp = fopen(LOG_DOSYA, "a");
    time_t simdi = time(NULL);
    struct tm *t = localtime(&simdi);
    if (fp == NULL) return;
    if (t != NULL) {
        fprintf(fp, "[%04d-%02d-%02d %02d:%02d:%02d] [%s] %-16s | %s\n",
                t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                t->tm_hour, t->tm_min, t->tm_sec, SISTEM_SURUM, islem, detay);
    } else {
        fprintf(fp, "[ZAMAN-YOK] [%s] %-16s | %s\n", SISTEM_SURUM, islem, detay);
    }
    fclose(fp);
}

void metniTemizle(const char *girdi, char *cikti, int boyut) {
    int i = 0;
    while (*girdi == ' ' || *girdi == '\t') girdi++;
    while (*girdi && *girdi != '\n' && *girdi != '\r' && i < boyut - 1) {
        cikti[i++] = *girdi++;
    }
    while (i > 0 && (cikti[i - 1] == ' ' || cikti[i - 1] == '\t')) i--;
    cikti[i] = '\0';
}

void acilKontrol(const char *satir) {
    char tmp[32];
    int i;
    metniTemizle(satir, tmp, sizeof(tmp));
    for (i = 0; tmp[i]; i++) tmp[i] = (char)toupper((unsigned char)tmp[i]);

    if (strcmp(tmp, ACIL_CIKIS_KODU) == 0) {
        if (gOturum.profilHazir) {
            if (profilKaydetTxt(&gOturum.aktifArac, ACIL_YEDEK_DOSYA)) {
                printf(RENK_BILGI "\n[YEDEK] Son arac bilgileriniz '%s' dosyasina kaydedildi." RENK_SIFIRLA, ACIL_YEDEK_DOSYA);
            }
        }
        sonDegerKaydet(&gOturum.sonDeger);
        oturumLogYaz("ACIL_CIKIS", "Kullanici E000000 kodu ile cikis yapti.");
        printf(RENK_UYARI "\n[CIKIS] %s (%s) isteginiz uzerine kapatildi.\n" RENK_SIFIRLA, SISTEM_ADI, SISTEM_SURUM);
        exit(0);
    }
}

int atlaKomutuMu(const char *satir) {
    char tmp[32];
    int i;
    metniTemizle(satir, tmp, sizeof(tmp));
    for (i = 0; tmp[i]; i++) tmp[i] = (char)toupper((unsigned char)tmp[i]);
    return (strcmp(tmp, ATLA_KODU) == 0 || strcmp(tmp, "ATLA") == 0);
}

int ornekO_TusuMu(const char *satir) {
    char tmp[16];
    metniTemizle(satir, tmp, sizeof(tmp));
    if (tmp[0] == '\0') return 1;
    if (tmp[1] == '\0' && (tmp[0] == 'O' || tmp[0] == 'o')) return 1;
    return 0;
}

int satirOkuGeriSayimli(char *tampon, int boyut, int timeoutSn) {
#ifdef _WIN32
    int idx = 0;
    time_t baslangic = time(NULL);
    int sonGosterilen = -1;
    int tusaBasildi = 0;

    while (1) {
        if (_kbhit()) {
            int ch = _getch();
            tusaBasildi = 1;
            if (ch == '\r' || ch == '\n') {
                printf("\n");
                tampon[idx] = '\0';
                return 1;
            } else if (ch == '\b' || ch == 127) {
                if (idx > 0) {
                    idx--;
                    printf("\b \b");
                }
            } else if (ch == 3) {
                exit(0);
            } else if (idx < boyut - 2 && ch >= 32) {
                tampon[idx++] = (char)ch;
                putchar(ch);
            }
        } else {
            if (!tusaBasildi && timeoutSn > 0) {
                int gecen = (int)(time(NULL) - baslangic);
                int kalan = timeoutSn - gecen;
                if (kalan <= 0) {
                    printf(RENK_SAYAC "\n   [SURE DOLDU - %d sn] Ortalama/ornek degerle devam ediliyor...\n" RENK_SIFIRLA, timeoutSn);
                    tampon[0] = '\0';
                    return 0;
                }
                if (kalan != sonGosterilen && (kalan % 15 == 0 || kalan <= 10)) {
                    printf(RENK_SAYAC " [%d sn] " RENK_SIFIRLA, kalan);
                    sonGosterilen = kalan;
                }
            }
            Sleep(40);
        }
    }
#else
    (void)timeoutSn;
    if (fgets(tampon, boyut, stdin) == NULL) return -1;
    return 1;
#endif
}

double birimDonusturVeAyikla(const char *girdi, char **sonPtr) {
    double val = strtod(girdi, sonPtr);
    char birim[32];
    int idx = 0;
    const char *s = *sonPtr;

    if (*sonPtr == girdi) return val;
    while (*s == ' ' || *s == '\t') s++;
    while (*s && *s != '\n' && *s != '\r' && *s != ' ' && *s != '\t' && idx < 30) {
        birim[idx++] = (char)tolower((unsigned char)*s);
        s++;
    }
    birim[idx] = '\0';

    if (idx > 0) {
        if (strcmp(birim, "mph") == 0) { val *= 1.609344; *sonPtr = (char *)s; }
        else if (strcmp(birim, "km") == 0 || strcmp(birim, "kmh") == 0 ||
                 strcmp(birim, "km/h") == 0 || strcmp(birim, "km/sa") == 0) { *sonPtr = (char *)s; }
        else if (strcmp(birim, "knot") == 0 || strcmp(birim, "kt") == 0) { val *= 1.852; *sonPtr = (char *)s; }
        else if (strcmp(birim, "bar") == 0) { *sonPtr = (char *)s; }
        else if (strcmp(birim, "psi") == 0) { val /= BAR_TO_PSI; *sonPtr = (char *)s; }
        else if (strcmp(birim, "ps") == 0 || strcmp(birim, "hp") == 0 || strcmp(birim, "kw") == 0) { *sonPtr = (char *)s; }
        else if (strcmp(birim, "ton") == 0 || strcmp(birim, "t") == 0) { val *= 1000.0; *sonPtr = (char *)s; }
        else if (strcmp(birim, "lb") == 0 || strcmp(birim, "lbs") == 0) { val *= 0.45359237; *sonPtr = (char *)s; }
        else if (strcmp(birim, "kn") == 0) { val *= 1000.0; *sonPtr = (char *)s; }
    }
    return val;
}

double okuVOrnek(const char *soru, double varsayilan, const char *ornekNot,
                 double minD, double maxD, int minDahil, const char *hata) {
    char satir[128], *p, *son;
    double deger;
    int durum;

    if (minDahil ? (varsayilan < minD || varsayilan > maxD) : (varsayilan <= minD || varsayilan > maxD)) {
        varsayilan = minDahil ? minD : (minD + 0.001);
    }
    if (gOturum.atlaAktif) return varsayilan;

    while (1) {
        if (ornekNot != NULL && ornekNot[0] != '\0') {
            printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (%s = %.4g)]: " RENK_SIFIRLA, soru, ornekNot, varsayilan);
        } else {
            printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (%.4g)]: " RENK_SIFIRLA, soru, varsayilan);
        }

        durum = satirOkuGeriSayimli(satir, sizeof(satir), gOturum.timeoutSaniye);
        if (durum < 0) hataVerVeKapat("Girdi akisi sonlandi.");
        if (durum == 0) return varsayilan;
        acilKontrol(satir);

        if (atlaKomutuMu(satir)) {
            gOturum.atlaAktif = 1;
            printf(RENK_BILGI "   [ATLA000000] Bu bolumun kalan sorulari ortalama degerlerle dolduruluyor...\n" RENK_SIFIRLA);
            return varsayilan;
        }
        if (ornekO_TusuMu(satir)) return varsayilan;

        for (p = satir; *p; p++) if (*p == ',') *p = '.';
        p = satir;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;

        deger = birimDonusturVeAyikla(p, &son);
        if (son == p) { printf(RENK_UYARI "   [UYARI] %s (Ornek icin O tusuna basin)\n" RENK_SIFIRLA, hata); continue; }
        while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') son++;
        if (*son != '\0' || !isfinite(deger)) { printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata); continue; }
        if (minDahil ? (deger < minD || deger > maxD) : (deger <= minD || deger > maxD)) {
            printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata); continue;
        }
        return deger;
    }
    return varsayilan;
}

double okuVCokluOrnek(const char *soru, double varsayilan,
                      const CokluOrnekSecenek *secenekler, int secenekSayisi,
                      double minD, double maxD, int minDahil, const char *hata) {
    char satir[128], temiz[64], *p, *son;
    double deger;
    int durum, k;

    if (gOturum.atlaAktif) return varsayilan;

    while (1) {
        printf(RENK_SORU "%s " RENK_BILGI "[", soru);
        for (k = 0; k < secenekSayisi; k++) {
            printf("%c:%s(%.3g)%s", secenekler[k].harf, secenekler[k].etiket, secenekler[k].deger,
                   (k < secenekSayisi - 1) ? ", " : "");
        }
        printf(" | O:Ortalama(%.3g)]: " RENK_SIFIRLA, varsayilan);

        durum = satirOkuGeriSayimli(satir, sizeof(satir), gOturum.timeoutSaniye);
        if (durum < 0) hataVerVeKapat("Girdi akisi sonlandi.");
        if (durum == 0) return varsayilan;
        acilKontrol(satir);

        if (atlaKomutuMu(satir)) {
            gOturum.atlaAktif = 1;
            printf(RENK_BILGI "   [ATLA000000] Bu bolumun kalan sorulari ortalama degerlerle dolduruluyor...\n" RENK_SIFIRLA);
            return varsayilan;
        }

        metniTemizle(satir, temiz, sizeof(temiz));
        if (temiz[0] == '\0') return varsayilan;

        if (temiz[1] == '\0') {
            char girilenHarf = (char)toupper((unsigned char)temiz[0]);
            for (k = 0; k < secenekSayisi; k++) {
                if (girilenHarf == (char)toupper((unsigned char)secenekler[k].harf)) {
                    printf(RENK_YANIT "   -> Secilen ornek (%s): %.4g\n" RENK_SIFIRLA,
                           secenekler[k].etiket, secenekler[k].deger);
                    return secenekler[k].deger;
                }
            }
            if (girilenHarf == 'O') return varsayilan;
        }

        for (p = satir; *p; p++) if (*p == ',') *p = '.';
        p = satir;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;

        deger = birimDonusturVeAyikla(p, &son);
        if (son == p) { printf(RENK_UYARI "   [UYARI] %s (Bas harf veya sayi girin)\n" RENK_SIFIRLA, hata); continue; }
        while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') son++;
        if (*son != '\0' || !isfinite(deger)) { printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata); continue; }
        if (minDahil ? (deger < minD || deger > maxD) : (deger <= minD || deger > maxD)) {
            printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata); continue;
        }
        return deger;
    }
    return varsayilan;
}

int okuIntOrnek(const char *soru, int varsayilan, const char *ornekNot,
                int minD, int maxD, const char *hata) {
    char satir[128], *p, *son;
    long deger;
    int durum;

    if (varsayilan < minD || varsayilan > maxD) varsayilan = minD;
    if (gOturum.atlaAktif) return varsayilan;

    while (1) {
        if (ornekNot != NULL && ornekNot[0] != '\0') {
            printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (%s = %d)]: " RENK_SIFIRLA, soru, ornekNot, varsayilan);
        } else {
            printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (%d)]: " RENK_SIFIRLA, soru, varsayilan);
        }

        durum = satirOkuGeriSayimli(satir, sizeof(satir), gOturum.timeoutSaniye);
        if (durum < 0) hataVerVeKapat("Girdi akisi sonlandi.");
        if (durum == 0) return varsayilan;
        acilKontrol(satir);

        if (atlaKomutuMu(satir)) {
            gOturum.atlaAktif = 1;
            printf(RENK_BILGI "   [ATLA000000] Bu bolumun kalan sorulari ortalama degerlerle dolduruluyor...\n" RENK_SIFIRLA);
            return varsayilan;
        }
        if (ornekO_TusuMu(satir)) return varsayilan;

        p = satir;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;

        deger = strtol(p, &son, 10);
        if (son == p) { printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata); continue; }
        while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') son++;
        if (*son != '\0' || deger < minD || deger > maxD) {
            printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata); continue;
        }
        return (int)deger;
    }
    return varsayilan;
}

char okuCharOrnek(const char *soru, char varsayilan,
                  const char *gecerliHarfler, const char *hata) {
    char satir[128], *p, secilen;
    int durum;
    if (gOturum.atlaAktif) return varsayilan;

    while (1) {
        printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (%c)]: " RENK_SIFIRLA, soru, varsayilan);
        durum = satirOkuGeriSayimli(satir, sizeof(satir), gOturum.timeoutSaniye);
        if (durum < 0) hataVerVeKapat("Girdi akisi sonlandi.");
        if (durum == 0) return varsayilan;
        acilKontrol(satir);

        if (atlaKomutuMu(satir)) {
            gOturum.atlaAktif = 1;
            return varsayilan;
        }
        if (ornekO_TusuMu(satir)) return varsayilan;

        p = satir;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        secilen = *p++;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p != '\0') { printf(RENK_UYARI "   [UYARI] Tek bir harf girin.\n" RENK_SIFIRLA); continue; }
        if (strchr(gecerliHarfler, secilen) != NULL) return secilen;
        printf(RENK_UYARI "   [UYARI] %s\n" RENK_SIFIRLA, hata);
    }
    return varsayilan;
}

double okuLastikOrnek(const char *soru, double varsayilanYuksuzCap) {
    char satir[128], *p, *son;
    double tabanMm, yanakOran, jantInc;
    int durum;
    if (gOturum.atlaAktif) return varsayilanYuksuzCap;

    while (1) {
        printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (205/55 R16)]: " RENK_SIFIRLA, soru);
        durum = satirOkuGeriSayimli(satir, sizeof(satir), gOturum.timeoutSaniye);
        if (durum < 0) hataVerVeKapat("Girdi akisi sonlandi.");
        if (durum == 0) return varsayilanYuksuzCap;
        acilKontrol(satir);

        if (atlaKomutuMu(satir)) {
            gOturum.atlaAktif = 1;
            return varsayilanYuksuzCap;
        }
        if (ornekO_TusuMu(satir)) return varsayilanYuksuzCap;

        for (p = satir; *p != '\0'; p++) {
            if (*p == ',') *p = '.';
            else if (*p == '/' || *p == '-' || *p == 'R' || *p == 'r' || *p == 'Z' || *p == 'z') *p = ' ';
        }
        p = satir;
        tabanMm = strtod(p, &son);
        if (son == p) { printf(RENK_UYARI "   [UYARI] Orn: 225/45 R17 veya O tusuna basin.\n" RENK_SIFIRLA); continue; }
        p = son;
        yanakOran = strtod(p, &son);
        if (son == p) { printf(RENK_UYARI "   [UYARI] Orn: 225/45 R17\n" RENK_SIFIRLA); continue; }
        p = son;
        jantInc = strtod(p, &son);
        if (son == p) { printf(RENK_UYARI "   [UYARI] Orn: 225/45 R17\n" RENK_SIFIRLA); continue; }

        while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') son++;
        if (*son != '\0' || tabanMm < 100.0 || tabanMm > 500.0 ||
            yanakOran < 20.0 || yanakOran > 95.0 || jantInc < 10.0 || jantInc > 30.0) {
            printf(RENK_UYARI "   [UYARI] Gecersiz lastik olcusu.\n" RENK_SIFIRLA); continue;
        }
        return (jantInc * 0.0254) + (2.0 * (tabanMm / 1000.0) * (yanakOran / 100.0));
    }
    return varsayilanYuksuzCap;
}

void okuMetinOrnek(const char *soru, const char *varsayilanMetin, char *hedef, int boyut) {
    char satir[256], *p;
    int len, durum;
    while (1) {
        printf(RENK_SORU "%s " RENK_BILGI "[O: Ornek (%s)]: " RENK_SIFIRLA, soru, varsayilanMetin);
        durum = satirOkuGeriSayimli(satir, sizeof(satir), gOturum.timeoutSaniye);
        if (durum < 0) hataVerVeKapat("Girdi akisi sonlandi.");
        if (durum == 0 || ornekO_TusuMu(satir)) {
            strncpy(hedef, varsayilanMetin, (size_t)(boyut - 1));
            hedef[boyut - 1] = '\0';
            return;
        }
        acilKontrol(satir);

        p = satir;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        len = (int)strlen(p);
        while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r' || p[len - 1] == ' ' || p[len - 1] == '\t')) {
            p[--len] = '\0';
        }
        strncpy(hedef, p, (size_t)(boyut - 1));
        hedef[boyut - 1] = '\0';
        return;
    }
}
