#include <math.h>
#include <string.h>
#include "../include/solver.h"
#include "../include/physics.h"

VmaxSonuc vmaxCoz(const AracProfil *p, double gucCarpani) {
    VmaxSonuc res;
    double kutle = toplamAracKutlesi(p);
    double alt = 0.0, ust = 600.0, orta = 0.0;
    int iter = 0, v, s;

    memset(&res, 0, sizeof(VmaxSonuc));
    res.ulasilanSonVites = 1;

    if (p->ortamTipi == ORTAM_UZAY) {
        double kuruKutle = kutle - p->yakitKutlesi;
        double ve = (p->ozgulItkiIsp > 1.0) ? (p->ozgulItkiIsp * NKA_YERCEKIMI) :
                    ((p->yakitDebisiKgS > 0.0) ? (p->maxItkiN / p->yakitDebisiKgS) : 3000.0);
        if (kuruKutle < kutle * 0.02) kuruKutle = kutle * 0.02;
        res.nihaiHizMs = ve * log(kutle / kuruKutle);
        res.aeroMaksHizMs = res.nihaiHizMs;
        return res;
    }

    if (p->ortamTipi == ORTAM_HAVA) {
        double vTarama = 1500.0, dv = 0.5, bulunanHiz = 0.0;
        while (vTarama > 15.0) {
            double fItki = anlikItkiKuvvetiHesapla(p, vTarama, 0, -1.0, gucCarpani, NULL, NULL);
            double fDir = toplamDirencHesapla(p, vTarama, kutle, 0.0);
            if (fItki >= fDir) { bulunanHiz = vTarama; break; }
            vTarama -= dv;
        }
        if (bulunanHiz > 0.0) {
            alt = bulunanHiz;
            ust = bulunanHiz + dv;
            for (iter = 0; iter < 55; iter++) {
                double fItki, fDir;
                orta = 0.5 * (alt + ust);
                fItki = anlikItkiKuvvetiHesapla(p, orta, 0, -1.0, gucCarpani, NULL, NULL);
                fDir = toplamDirencHesapla(p, orta, kutle, 0.0);
                if (fItki >= fDir) alt = orta;
                else ust = orta;
            }
            bulunanHiz = 0.5 * (alt + ust);
        }
        res.aeroMaksHizMs = bulunanHiz;
        res.nihaiHizMs = bulunanHiz;
        res.vmaxDirencSinirladi = 1;
        return res;
    }

    while (toplamDirencHesapla(p, ust, kutle, 0.0) <
           anlikItkiKuvvetiHesapla(p, ust, p->vitesSayisi - 1, -1.0, gucCarpani, NULL, NULL)) {
        ust *= 2.0;
        if (ust > 2500.0 || !isfinite(ust)) { ust = 2500.0; break; }
    }

    while ((ust - alt) > (1e-7 * (1.0 + orta)) && iter < 160) {
        double fAlt = anlikItkiKuvvetiHesapla(p, alt, p->vitesSayisi - 1, -1.0, gucCarpani, NULL, NULL) -
                      toplamDirencHesapla(p, alt, kutle, 0.0);
        double fUst = anlikItkiKuvvetiHesapla(p, ust, p->vitesSayisi - 1, -1.0, gucCarpani, NULL, NULL) -
                      toplamDirencHesapla(p, ust, kutle, 0.0);
        double fOrta;

        if (fabs(fAlt - fUst) > 1e-9 && (iter % 2 == 1)) {
            orta = alt - fAlt * (ust - alt) / (fUst - fAlt);
            if (orta <= alt || orta >= ust) orta = 0.5 * (alt + ust);
        } else {
            orta = 0.5 * (alt + ust);
        }

        fOrta = anlikItkiKuvvetiHesapla(p, orta, p->vitesSayisi - 1, -1.0, gucCarpani, NULL, NULL) -
                toplamDirencHesapla(p, orta, kutle, 0.0);
        if (fOrta > 0.0) alt = orta;
        else ust = orta;
        iter++;
    }
    res.aeroMaksHizMs = orta;
    res.nihaiHizMs = orta;

    if (p->ortamTipi == ORTAM_KARA && p->sanzimanAktif) {
        double sanzimanMaksMs = 0.0;
        for (v = 0; v < p->vitesSayisi; v++) {
            double toplamOran = p->vitesOranlari[v] * p->diferansiyelOrani;
            double vMin = devirdenTamHizHesapla(p->rolantiRpm, toplamOran, p->temelYukluYaricap, p->sogukLastikBar, p->boylamsalKaymaOrani);
            double vMax = devirdenTamHizHesapla(p->kesiciRpm, toplamOran, p->temelYukluYaricap, p->sogukLastikBar, p->boylamsalKaymaOrani);
            double vBas, dh;
            int adim = 600, tamamlandi = 1;

            if (v > 0 && sanzimanMaksMs < vMin) break;
            vBas = (v == 0) ? 0.5 : sanzimanMaksMs;
            if (vBas >= vMax) continue;

            if (v > 0) {
                double fGecisItki = anlikItkiKuvvetiHesapla(p, vBas, v, -1.0, gucCarpani, NULL, NULL);
                double fGecisDirenc = toplamDirencHesapla(p, vBas, kutle, 0.0);
                if (fGecisItki < fGecisDirenc) continue;
            }

            dh = (vMax - vBas) / adim;
            for (s = 1; s <= adim; s++) {
                double vAnlik = vBas + s * dh;
                int pFlag = 0, kFlag = 0;
                double fItki = anlikItkiKuvvetiHesapla(p, vAnlik, v, -1.0, gucCarpani, &pFlag, &kFlag);
                double fDirenc = toplamDirencHesapla(p, vAnlik, kutle, 0.0);

                if (kFlag) break;
                if (fItki >= fDirenc) {
                    sanzimanMaksMs = vAnlik;
                    res.ulasilanSonVites = v + 1;
                } else {
                    tamamlandi = 0;
                    if (pFlag) res.vmaxPatinajSinirladi = 1;
                    else res.vmaxDirencSinirladi = 1;
                    break;
                }
            }
            if (tamamlandi) {
                res.vmaxKesiciSinirladi = 1;
                res.kesiciVitesNo = v + 1;
            } else {
                res.vmaxKesiciSinirladi = 0;
            }
        }
        res.nihaiHizMs = sanzimanMaksMs;
    }

    if (p->ortamTipi == ORTAM_KARA && p->cekisAktif && (res.nihaiHizMs * 3.6) > p->lastikHizEndeksiKmh) {
        res.nihaiHizMs = p->lastikHizEndeksiKmh / 3.6;
        res.lastikEndeksiSinirladi = 1;
    }

    if (p->limitHizKmh > 0.0 && (res.nihaiHizMs * 3.6) > p->limitHizKmh) {
        res.nihaiHizMs = p->limitHizKmh / 3.6;
        res.yazilimLimitoruSinirladi = 1;
    }

    {
        double ruzgarMs = p->ruzgarKmh / 3.6;
        double bagilHiz = res.nihaiHizMs + ruzgarMs;
        double pMotor = p->maxGucWatt * gucCarpani * ortamGucCarpani(p);
        res.kayipAeroWatt = 0.5 * p->akiskanYogunlugu * p->cd * p->referansAlan * bagilHiz * bagilHiz * res.nihaiHizMs;
        res.kayipAktarmaWatt = pMotor * (1.0 - p->aktarmaVerimi);
        res.kayipCalkantiWatt = p->calkantiKatsayisi * res.nihaiHizMs * res.nihaiHizMs;
        res.netTekerlekGucuVmaxWatt = (pMotor * p->aktarmaVerimi) - res.kayipCalkantiWatt;
        if (res.netTekerlekGucuVmaxWatt < 0.0) res.netTekerlekGucuVmaxWatt = 0.0;
        res.kayipYuvarlanmaWatt = res.netTekerlekGucuVmaxWatt - res.kayipAeroWatt;
        if (res.kayipYuvarlanmaWatt < 0.0) res.kayipYuvarlanmaWatt = 0.0;
    }

    return res;
}

double anlikIvmeHesapla(const AracProfil *p, double hizMs, double anlikKutle,
                        int aktifVites, double gecenSureS, int vitesDegisiyor) {
    double fItki = 0.0;
    double fDirenc = toplamDirencHesapla(p, hizMs, anlikKutle, 0.0);
    double efektifKutle = anlikKutle;

    if (p->limitHizKmh > 0.0 && (hizMs * 3.6) >= p->limitHizKmh) return 0.0;

    if (!vitesDegisiyor) {
        fItki = anlikItkiKuvvetiHesapla(p, hizMs, aktifVites, gecenSureS, 1.0, NULL, NULL);
    }

    if ((p->motorTipi == MOTOR_ROKET || p->motorTipi == MOTOR_IYON_UZAY) && p->yakitKutlesi > 0.0 &&
        anlikKutle <= (toplamAracKutlesi(p) - p->yakitKutlesi) + 1e-9) {
        fItki = 0.0;
    }

    if (p->ortamTipi == ORTAM_KARA) {
        if (p->sanzimanAktif) {
            int vIdx = (aktifVites < 0) ? 0 : ((aktifVites >= p->vitesSayisi) ? (p->vitesSayisi - 1) : aktifVites);
            double oran = p->vitesOranlari[vIdx] * p->diferansiyelOrani;
            efektifKutle = anlikKutle * (1.04 + 0.0025 * oran * oran);
        } else {
            efektifKutle = anlikKutle * 1.04;
        }
    } else if (p->ortamTipi == ORTAM_RAY) {
        efektifKutle = anlikKutle * 1.06;
    } else if (p->ortamTipi == ORTAM_DENIZ_USTU || p->ortamTipi == ORTAM_DENIZ_ALTI) {
        efektifKutle = anlikKutle * (1.0 + gOturum.katsayilar.ekSuKutlesiOrani);
    }

    return (fItki - fDirenc) / efektifKutle;
}

double esikOrani(double a0, double a1, double esik) {
    double f;
    if (a1 <= a0) return 1.0;
    f = (esik - a0) / (a1 - a0);
    if (f < 0.0) f = 0.0;
    if (f > 1.0) f = 1.0;
    return f;
}

void hizlanmaSimulasyonu(const AracProfil *p, double maksSureS, double dt, ZamanSerisiSonuc *son) {
    double t = 0.0, v = 0.0, x = 0.0;
    double baslangicToplamKutle = toplamAracKutlesi(p);
    double anlikKutle = baslangicToplamKutle;
    double kuruKutle = baslangicToplamKutle - p->yakitKutlesi;
    int aktifVites = 0;
    double vitesGecisKalanS = 0.0;
    double a1, a2, a3, a4, aOrtalama;
    double toplamOran, rDyn, rpm, sonrakiOran, sonrakiRpm, itkiMevcut, itkiSonraki;
    double vOnce, xOnce, vYeniKmh, f;
    int vitesDegisiyor;

    memset(son, 0, sizeof(ZamanSerisiSonuc));
    son->sureRolloutS = -1.0;
    son->sure0_60Kmh = -1.0;
    son->sure0_100Kmh = -1.0;
    son->sure0_200Kmh = -1.0;
    son->sure100_200Kmh = -1.0;
    son->sure0_300Kmh = -1.0;
    son->sure0_400m = -1.0;
    son->sure0_1000m = -1.0;
    son->sureKalkisS = -1.0;
    son->mesafeKalkisM = -1.0;

    if (kuruKutle < baslangicToplamKutle * 0.02) kuruKutle = baslangicToplamKutle * 0.02;

    if ((p->motorTipi == MOTOR_ROKET || p->motorTipi == MOTOR_IYON_UZAY) && p->yakitKutlesi > 0.0) {
        double ve = (p->ozgulItkiIsp > 1.0) ? (p->ozgulItkiIsp * NKA_YERCEKIMI) :
                    ((p->yakitDebisiKgS > 0.0) ? (p->maxItkiN / p->yakitDebisiKgS) : 3000.0);
        son->deltaVMs = ve * log(baslangicToplamKutle / kuruKutle);
    }

    while (t <= maksSureS) {
        vitesDegisiyor = (vitesGecisKalanS > 0.0) ? 1 : 0;

        if (p->ortamTipi == ORTAM_KARA && p->sanzimanAktif && !vitesDegisiyor && aktifVites < (p->vitesSayisi - 1)) {
            toplamOran = p->vitesOranlari[aktifVites] * p->diferansiyelOrani;
            sonrakiOran = p->vitesOranlari[aktifVites + 1] * p->diferansiyelOrani;
            rDyn = dinamikEfektifYaricap(p->temelYukluYaricap, v, p->sogukLastikBar);
            rpm = (v * toplamOran) / (rDyn * RPM_TO_RAD_S * (1.0 - p->boylamsalKaymaOrani));
            sonrakiRpm = (v * sonrakiOran) / (rDyn * RPM_TO_RAD_S * (1.0 - p->boylamsalKaymaOrani));
            itkiMevcut = anlikItkiKuvvetiHesapla(p, v, aktifVites, t, 1.0, NULL, NULL);
            itkiSonraki = anlikItkiKuvvetiHesapla(p, v, aktifVites + 1, t, 1.0, NULL, NULL);

            if (rpm >= p->kesiciRpm * 0.992 ||
                (sonrakiRpm > (p->rolantiRpm + 600.0) && itkiSonraki > itkiMevcut * 1.002)) {
                aktifVites++;
                vitesGecisKalanS = p->vitesGecisSuresi;
                vitesDegisiyor = (vitesGecisKalanS > 0.0) ? 1 : 0;
            }
        }

        a1 = anlikIvmeHesapla(p, v, anlikKutle, aktifVites, t, vitesDegisiyor);
        a2 = anlikIvmeHesapla(p, v + 0.5 * dt * a1, anlikKutle, aktifVites, t + 0.5 * dt, vitesDegisiyor);
        a3 = anlikIvmeHesapla(p, v + 0.5 * dt * a2, anlikKutle, aktifVites, t + 0.5 * dt, vitesDegisiyor);
        a4 = anlikIvmeHesapla(p, v + dt * a3, anlikKutle, aktifVites, t + dt, vitesDegisiyor);
        aOrtalama = (a1 + 2.0 * a2 + 2.0 * a3 + a4) / 6.0;

        if ((aOrtalama / NKA_YERCEKIMI) > son->maxIvmeG) {
            son->maxIvmeG = aOrtalama / NKA_YERCEKIMI;
        }

        vOnce = v;
        xOnce = x;
        x += (v * dt) + (0.5 * aOrtalama * dt * dt);
        v += aOrtalama * dt;
        if (v < 0.0) v = 0.0;

        if (son->sureRolloutS < 0.0 && x >= 0.3048)
            son->sureRolloutS = t + dt * esikOrani(xOnce, x, 0.3048);
        if (son->sure0_400m < 0.0 && x >= 400.0) {
            f = esikOrani(xOnce, x, 400.0);
            son->sure0_400m = t + f * dt;
            son->hiz400mKmh = (vOnce + f * (v - vOnce)) * 3.6;
        }
        if (son->sure0_1000m < 0.0 && x >= 1000.0) {
            f = esikOrani(xOnce, x, 1000.0);
            son->sure0_1000m = t + f * dt;
            son->hiz1000mKmh = (vOnce + f * (v - vOnce)) * 3.6;
        }

        vYeniKmh = v * 3.6;
        if (son->sure0_60Kmh < 0.0 && vYeniKmh >= 60.0)
            son->sure0_60Kmh = t + dt * esikOrani(vOnce * 3.6, vYeniKmh, 60.0);
        if (son->sure0_100Kmh < 0.0 && vYeniKmh >= 100.0)
            son->sure0_100Kmh = t + dt * esikOrani(vOnce * 3.6, vYeniKmh, 100.0);
        if (son->sure0_200Kmh < 0.0 && vYeniKmh >= 200.0)
            son->sure0_200Kmh = t + dt * esikOrani(vOnce * 3.6, vYeniKmh, 200.0);
        if (son->sure0_300Kmh < 0.0 && vYeniKmh >= 300.0)
            son->sure0_300Kmh = t + dt * esikOrani(vOnce * 3.6, vYeniKmh, 300.0);

        if (p->ortamTipi == ORTAM_HAVA && p->motorTipi != MOTOR_ROKET &&
            p->kanatAciklikOrani > 0.5 && son->sureKalkisS < 0.0 &&
            p->referansAlan > 0.0 && p->akiskanYogunlugu > 0.0) {
            double vKalkisMs = sqrt((2.0 * anlikKutle * p->yercekimi) /
                                    (p->akiskanYogunlugu * p->referansAlan * HAVA_KALKIS_CL));
            if (v >= vKalkisMs) {
                f = esikOrani(vOnce, v, vKalkisMs);
                son->sureKalkisS = t + f * dt;
                son->mesafeKalkisM = xOnce + f * (x - xOnce);
                son->hizKalkisKmh = vKalkisMs * 3.6;
            }
        }

        if (vitesGecisKalanS > 0.0) {
            vitesGecisKalanS -= dt;
            if (vitesGecisKalanS < 0.0) vitesGecisKalanS = 0.0;
        }

        if ((p->motorTipi == MOTOR_ROKET || p->motorTipi == MOTOR_IYON_UZAY) && anlikKutle > kuruKutle) {
            double debi = (p->yakitDebisiKgS > 0.0) ? p->yakitDebisiKgS :
                          ((p->ozgulItkiIsp > 1.0) ? (p->maxItkiN / (p->ozgulItkiIsp * NKA_YERCEKIMI)) : 1.0);
            anlikKutle -= debi * dt;
            if (anlikKutle < kuruKutle) anlikKutle = kuruKutle;
        }

        t += dt;
    }

    son->ulasilanSonHizKmh = v * 3.6;
    son->alinanToplamMesafeM = x;
    if (son->sure0_100Kmh > 0.0 && son->sure0_200Kmh > 0.0) {
        son->sure100_200Kmh = son->sure0_200Kmh - son->sure0_100Kmh;
    }
}

FrenSonuc frenSimulasyonu(const AracProfil *p, double baslangicHizKmh, double hedefHizKmh) {
    FrenSonuc res;
    double dt = 0.01;
    double v0 = baslangicHizKmh / 3.6;
    double v = v0;
    double vHedef = hedefHizKmh / 3.6;
    double t = 0.0, x = 0.0;
    double kutle = toplamAracKutlesi(p);
    double toplamG = 0.0;
    double fadeCarpaniSon = 1.0;
    int adim = 0;

    memset(&res, 0, sizeof(FrenSonuc));
    if (v <= vHedef) return res;

    x += v * p->frenTepkiSuresi;
    t += p->frenTepkiSuresi;

    while (v > vHedef && t < 1800.0) {
        double fDirenc = toplamDirencHesapla(p, v, kutle, 0.0);
        double fFren = p->maxFrenKuvvetiN;
        double fToplamYavaslatma, yavaslamaIvme, gAnlik;

        if (p->ortamTipi == ORTAM_KARA) {
            double egimRad = atan(p->egimYuzde / 100.0);
            double ruzgarMs = p->ruzgarKmh / 3.6;
            double bagilHiz = v + ruzgarMs;
            double normalKuvvet = (kutle * p->yercekimi * cos(egimRad)) -
                                  (0.5 * p->akiskanYogunlugu * p->clKatsayisi * p->referansAlan * bagilHiz * fabs(bagilHiz));
            double emilenKj = 0.5 * kutle * (v0 * v0 - v * v) / 1000.0;
            double fadeCarpan = 1.0 - p->brakeFadeKatsayisi * emilenKj;
            double efektifMu = p->surtunmeMu * lastikBasincMuCarpani(p->sogukLastikBar);
            double maxTutunmaFreni = (normalKuvvet > 0.0) ? (efektifMu * normalKuvvet) : 0.0;

            if (fadeCarpan < gOturum.katsayilar.fadeTabanCarpani) fadeCarpan = gOturum.katsayilar.fadeTabanCarpani;
            fFren *= fadeCarpan;
            fadeCarpaniSon = fadeCarpan;
            if (p->cekisAktif && fFren > maxTutunmaFreni) fFren = maxTutunmaFreni;
        } else if (p->ortamTipi == ORTAM_RAY && p->motorTipi != MOTOR_MAGLEV) {
            double maxRayFreni = p->rayAdhezyonMu * kutle * p->yercekimi * 0.85;
            if (fFren > maxRayFreni) fFren = maxRayFreni;
        }

        fToplamYavaslatma = fFren + fDirenc;
        if (fToplamYavaslatma <= 1.0) fToplamYavaslatma = 1.0;

        yavaslamaIvme = fToplamYavaslatma / kutle;
        gAnlik = yavaslamaIvme / NKA_YERCEKIMI;
        if (gAnlik > res.tepeYavaslamaG) res.tepeYavaslamaG = gAnlik;

        toplamG += gAnlik;
        adim++;

        if (v - yavaslamaIvme * dt <= vHedef) {
            double dtSon = (v - vHedef) / yavaslamaIvme;
            x += (v * dtSon) - (0.5 * yavaslamaIvme * dtSon * dtSon);
            t += dtSon;
            v = vHedef;
            break;
        }

        x += (v * dt) - (0.5 * yavaslamaIvme * dt * dt);
        v -= yavaslamaIvme * dt;
        t += dt;
    }

    res.frenMesafesiM = x;
    res.frenSuresiS = t;
    res.ortalamaYavaslamaG = (adim > 0) ? (toplamG / adim) : 0.0;
    res.fadeCarpaniSon = fadeCarpaniSon;
    return res;
}

/* Sabit hizi korumak icin gereken enerji. Yalniz kara araclari icindir. */
TuketimSonuc tuketimHesapla(const AracProfil *p, double hizKmh) {
    TuketimSonuc res;
    double v = hizKmh / 3.6;
    double kuvvet, motorGucuWatt;

    memset(&res, 0, sizeof(TuketimSonuc));
    if (hizKmh <= 0.0 || p->aktarmaVerimi <= 0.0) return res;

    kuvvet = toplamDirencHesapla(p, v, toplamAracKutlesi(p), 0.0) + p->calkantiKatsayisi * v;
    if (kuvvet <= 0.0) return res;
    motorGucuWatt = kuvvet * v / p->aktarmaVerimi;

    if (p->motorTipi == MOTOR_ELEKTRIKLI) {
        res.miktar100Km = (motorGucuWatt / 1000.0) * (100.0 / hizKmh);
    } else {
        double carpan = (p->altTur == ALTTUR_KARA_AGIR) ? SEYIR_BSFC_AGIR : SEYIR_BSFC_OTOMOBIL;
        double co2KgL = (p->yakitYogunlukKgL > 0.79) ? DIZEL_CO2_KG_L : BENZIN_CO2_KG_L;
        double yakitKgSaat;
        if (p->yakitYogunlukKgL <= 0.0) return res;
        yakitKgSaat = p->bsfcMinG_kWh * carpan * (motorGucuWatt / 1000.0) / 1000.0;
        res.miktar100Km = (yakitKgSaat / p->yakitYogunlukKgL) * (100.0 / hizKmh);
        res.co2GKm = res.miktar100Km * co2KgL * 10.0;
    }
    if (res.miktar100Km > 0.0) res.menzilKm = p->depoKapasiteLitreVeyaKwh / res.miktar100Km * 100.0;
    return res;
}

/* Duz yolda lastik tutunmasinin izin verdigi viraj hizi (m/s). Devrilme hesaba katilmaz.
 * Yere basma kuvveti siniri tamamen kaldiriyorsa 0 doner. */
double virajHiziHesapla(const AracProfil *p, double yaricapM) {
    double kutle = toplamAracKutlesi(p);
    double mu = p->surtunmeMu * lastikBasincMuCarpani(p->sogukLastikBar);
    double payda = (kutle / yaricapM) + (mu * 0.5 * p->akiskanYogunlugu * p->clKatsayisi * p->referansAlan);
    if (payda <= 0.0) return 0.0;
    return sqrt(mu * kutle * p->yercekimi / payda);
}
