#include <math.h>
#include "../include/physics.h"

double toplamAracKutlesi(const AracProfil *p) {
    return p->baslangicKutle + p->yukKutlesi;
}

double atmosferHavaYogunluguHesapla(double sicaklikC, double basincPa, double bagilNemYuzde) {
    double kelvin = sicaklikC + 273.15;
    double doygunBuharPa = 610.78 * exp((17.27 * sicaklikC) / (sicaklikC + 237.3));
    double buharBasinciPa = (bagilNemYuzde / 100.0) * doygunBuharPa;
    double kuruHavaBasinciPa = basincPa - buharBasinciPa;
    if (kuruHavaBasinciPa < 0.0) kuruHavaBasinciPa = 0.0;
    return (kuruHavaBasinciPa / (287.058 * kelvin)) + (buharBasinciPa / (461.495 * kelvin));
}

double ortamGucCarpani(const AracProfil *p) {
    double yogunlukOrani = p->akiskanYogunlugu / NSA_HAVA_YOGUNLUGU;
    if (p->ortamTipi != ORTAM_KARA) return 1.0;
    if (p->motorTipi == MOTOR_ELEKTRIKLI) return 1.0;
    if (p->motorTipi == MOTOR_ICTEN_YANMALI) {
        if (p->turboDolumSuresi > 0.05) return pow(yogunlukOrani, 0.35);
        return pow(yogunlukOrani, 0.85);
    }
    return 1.0;
}

double basincDuzeltmeliCrr(double crr0, double sogukBasincBar, double hizMs) {
    double hizBasincArtisi = gOturum.katsayilar.lastikBasincArtisBar * (1.0 - exp(-(hizMs * hizMs) / 2500.0));
    double anlikBasincBar = sogukBasincBar + hizBasincArtisi;
    if (anlikBasincBar < 0.8) anlikBasincBar = 0.8;
    return crr0 * pow(REF_LASTIK_BAR / anlikBasincBar, 0.48);
}

double lastikBasincMuCarpani(double sogukBasincBar) {
    double sapma = fabs(sogukBasincBar - REF_LASTIK_BAR);
    double carpan = 1.0 - 0.045 * (sapma * sapma);
    if (carpan < 0.80) carpan = 0.80;
    return carpan;
}

double dinamikEfektifYaricap(double temelYukluYaricap, double hizMs, double sogukBasincBar) {
    double basincYaricapFaktoru = 1.0 + 0.003 * (sogukBasincBar - REF_LASTIK_BAR);
    return temelYukluYaricap * basincYaricapFaktoru * (1.0 + 1.4e-6 * hizMs * hizMs);
}

double devirdenTamHizHesapla(double rpm, double toplamOran, double temelYukluYaricap,
                             double sogukBasincBar, double kaymaOrani) {
    double v = (rpm * temelYukluYaricap * RPM_TO_RAD_S * (1.0 - kaymaOrani)) / toplamOran;
    int j;
    for (j = 0; j < 3; j++) {
        double rDyn = dinamikEfektifYaricap(temelYukluYaricap, v, sogukBasincBar);
        v = (rpm * rDyn * RPM_TO_RAD_S * (1.0 - kaymaOrani)) / toplamOran;
    }
    return v;
}

double motorTorkuHesapla(const AracProfil *p, double rpm, double gucCarpani) {
    int elektrikliMod = (p->motorTipi == MOTOR_ELEKTRIKLI) ? 1 : 0;
    double maxTorkNm = p->maxTorkNm * gucCarpani;
    double maxGucWatt = p->maxGucWatt * gucCarpani;
    double omega, oran, norm, tork, gucTorkSiniri;
    double gecisFarkRpm = (p->maxGucRpm - p->torkBitisRpm < 100.0) ? 100.0 : (p->maxGucRpm - p->torkBitisRpm);
    double redlineFarkRpm = (p->maxGucRpm > 0.0) ? (p->maxGucRpm * 0.25) : 500.0;
    double torkAtMaxGuc = (p->maxGucRpm > 0.0) ? (maxGucWatt / (p->maxGucRpm * RPM_TO_RAD_S)) : maxTorkNm;

    if (rpm < 0.0) return 0.0;

    if (elektrikliMod) {
        if (rpm <= p->torkBitisRpm) return maxTorkNm;
        omega = rpm * RPM_TO_RAD_S;
        if (omega < 1e-6) omega = 1e-6;
        if (rpm <= p->maxGucRpm) {
            norm = (rpm - p->torkBitisRpm) / gecisFarkRpm;
            tork = maxTorkNm - (maxTorkNm - torkAtMaxGuc) * pow(norm, 1.15);
        } else {
            double hedefKesiciGuc = maxGucWatt * (1.0 - p->redlineDropOrani);
            double anlikGuc;
            norm = (rpm - p->maxGucRpm) / redlineFarkRpm;
            if (norm > 1.0) norm = 1.0;
            anlikGuc = maxGucWatt - (maxGucWatt - hedefKesiciGuc) * (norm * norm);
            tork = anlikGuc / omega;
            return (tork > 0.0) ? tork : 0.0;
        }
        gucTorkSiniri = maxGucWatt / omega;
        return (tork > gucTorkSiniri) ? gucTorkSiniri : tork;
    }

    if (rpm == 0.0) return 0.0;
    omega = rpm * RPM_TO_RAD_S;
    if (omega < 1e-6) omega = 1e-6;

    if (rpm < p->torkBaslangicRpm) {
        oran = (p->torkBaslangicRpm > 0.0) ? (rpm / p->torkBaslangicRpm) : 1.0;
        tork = maxTorkNm * (0.65 + 0.35 * (2.0 * oran - oran * oran));
    } else if (rpm <= p->torkBitisRpm) {
        tork = maxTorkNm;
    } else if (rpm <= p->maxGucRpm) {
        norm = (rpm - p->torkBitisRpm) / gecisFarkRpm;
        tork = maxTorkNm - (maxTorkNm - torkAtMaxGuc) * pow(norm, 1.25);
    } else {
        double hedefKesiciGuc = maxGucWatt * (1.0 - p->redlineDropOrani);
        double anlikGuc;
        norm = (rpm - p->maxGucRpm) / redlineFarkRpm;
        if (norm > 1.0) norm = 1.0;
        anlikGuc = maxGucWatt - (maxGucWatt - hedefKesiciGuc) * (norm * norm);
        tork = anlikGuc / omega;
        return (tork > 0.0) ? tork : 0.0;
    }

    gucTorkSiniri = maxGucWatt / omega;
    return (tork > gucTorkSiniri) ? gucTorkSiniri : tork;
}

double toplamDirencHesapla(const AracProfil *p, double hizMs, double anlikKutle, double ekFrenCdA) {
    double ruzgarMs = p->ruzgarKmh / 3.6;
    double bagilHiz = hizMs + ruzgarMs;
    double q = 0.5 * p->akiskanYogunlugu * bagilHiz * fabs(bagilHiz);
    double egimRad = atan(p->egimYuzde / 100.0);
    double cosEgim = cos(egimRad);
    double sinEgim = sin(egimRad);

    if (p->ortamTipi == ORTAM_UZAY) {
        return anlikKutle * p->yercekimi * sinEgim;
    }

    if (p->ortamTipi == ORTAM_KARA) {
        double egimKuvveti = anlikKutle * p->yercekimi * sinEgim;
        double havaDirenci = 0.5 * p->akiskanYogunlugu * (p->cd * p->referansAlan + ekFrenCdA) * bagilHiz * fabs(bagilHiz);
        double normalKuvvet = (anlikKutle * p->yercekimi * cosEgim) -
                              (0.5 * p->akiskanYogunlugu * p->clKatsayisi * p->referansAlan * bagilHiz * fabs(bagilHiz));
        double anlikCrr = basincDuzeltmeliCrr(p->crr0, p->sogukLastikBar, hizMs);
        if (normalKuvvet < 0.0) normalKuvvet = 0.0;
        return havaDirenci + (anlikCrr * (1.0 + 0.00004 * hizMs * hizMs) * normalKuvvet) + egimKuvveti;
    }

    if (p->ortamTipi == ORTAM_RAY) {
        double egimKuvveti = anlikKutle * p->yercekimi * sinEgim;
        double kurpDirenciN = 0.0;
        double aeroDirenc = 0.5 * p->akiskanYogunlugu * (p->cd * p->referansAlan + ekFrenCdA) * bagilHiz * fabs(bagilHiz);

        if (p->kurpYaricapiM > 50.0) {
            double ton = anlikKutle / 1000.0;
            kurpDirenciN = ton * (650.0 / p->kurpYaricapiM) * NKA_YERCEKIMI;
        }

        if (p->motorTipi == MOTOR_MAGLEV) {
            double manyetikDrag = 0.0;
            if (hizMs > 0.1 && p->maglevGecisHiziMs > 0.5) {
                double oran = hizMs / p->maglevGecisHiziMs;
                manyetikDrag = p->maglevTepeSuruklemeN * ((2.0 * oran) / (1.0 + oran * oran));
            }
            return manyetikDrag + aeroDirenc + kurpDirenciN + egimKuvveti;
        } else {
            double davisMekanik = (p->davisA_N * cosEgim) + (p->davisB_NsM * hizMs);
            double davisAero = p->davisC_Ns2M2 * (p->akiskanYogunlugu / NSA_HAVA_YOGUNLUGU) * bagilHiz * fabs(bagilHiz);
            return davisMekanik + davisAero + kurpDirenciN + egimKuvveti;
        }
    }

    if (p->ortamTipi == ORTAM_HAVA) {
        double mach = (p->sesHiziMs > 1.0) ? (fabs(bagilHiz) / p->sesHiziMs) : 0.0;
        double dalgaCarpani = 1.0, induklenmisDirenc = 0.0, yerSurtunme = 0.0;
        double parazitDirenc, agirlik, dinamikBasinc, clGereken, clKullan, cdi;
        int yerde;

        if (mach > 0.85 && mach < 1.25) {
            double x = (mach - 0.85) / 0.40;
            dalgaCarpani = 1.0 + 1.35 * sin(x * PI * 0.5);
        } else if (mach >= 1.25) {
            dalgaCarpani = 1.85 + 0.35 / sqrt(mach * mach - 1.0 + 0.25);
        }

        parazitDirenc = q * (p->cd * dalgaCarpani * p->referansAlan + ekFrenCdA);
        agirlik = anlikKutle * p->yercekimi;
        dinamikBasinc = 0.5 * p->akiskanYogunlugu * bagilHiz * bagilHiz;

        if (dinamikBasinc * p->referansAlan > 1e-6) {
            clGereken = (agirlik * cosEgim) / (dinamikBasinc * p->referansAlan);
        } else {
            clGereken = 1e9;
        }
        yerde = (clGereken > HAVA_KALKIS_CL) ? 1 : 0;
        clKullan = yerde ? HAVA_CL_YER : clGereken;

        if (yerde && p->yerSurtunmeKatsayisi > 0.0 && hizMs > 0.0) {
            yerSurtunme = p->yerSurtunmeKatsayisi * (agirlik * cosEgim - dinamikBasinc * p->referansAlan * HAVA_CL_YER);
            if (yerSurtunme < 0.0) yerSurtunme = 0.0;
        }

        if (fabs(bagilHiz) > 1.0 && p->kanatAciklikOrani > 0.5 && gOturum.katsayilar.oswaldVerimi > 0.1) {
            cdi = (clKullan * clKullan) / (PI * p->kanatAciklikOrani * gOturum.katsayilar.oswaldVerimi);
            induklenmisDirenc = dinamikBasinc * cdi * p->referansAlan * ((bagilHiz >= 0.0) ? 1.0 : -1.0);
        }
        return parazitDirenc + induklenmisDirenc + yerSurtunme + (agirlik * sinEgim);
    }

    if (p->ortamTipi == ORTAM_DENIZ_USTU) {
        double kinematikViskozite = 1.19e-6;
        double reynolds = (fabs(bagilHiz) * p->suHattiBoyuMetre) / kinematikViskozite;
        double cf = 0.0, cw = 0.0;
        double froude = (p->suHattiBoyuMetre > 0.1) ? (fabs(bagilHiz) / sqrt(p->yercekimi * p->suHattiBoyuMetre)) : 0.0;
        double surtunmeDirenc, dalgaDirenc, ustHavaDirenc;

        if (reynolds > 1000.0) {
            double logRe = log10(reynolds) - 2.0;
            cf = 0.075 / (logRe * logRe);
        }
        if (froude > 0.05) {
            if (froude <= 0.45) cw = 0.0045 * pow(froude / 0.45, 4.0);
            else {
                double df = (froude - 0.45) / 0.35;
                cw = 0.0045 * exp(-(df * df));
            }
        }
        surtunmeDirenc = q * cf * p->islakYuzeyAlani;
        dalgaDirenc = q * cw * p->islakYuzeyAlani;
        ustHavaDirenc = 0.5 * NSA_HAVA_YOGUNLUGU * p->cd * p->referansAlan * bagilHiz * fabs(bagilHiz);
        return surtunmeDirenc + dalgaDirenc + ustHavaDirenc + (anlikKutle * p->yercekimi * sinEgim);
    }

    return q * (p->cd * p->referansAlan + ekFrenCdA) + (anlikKutle * p->yercekimi * sinEgim);
}

double anlikItkiKuvvetiHesapla(const AracProfil *p, double hizMs, int aktifVites,
                               double gecenSureS, double gucCarpani,
                               int *patinajOldu, int *kesiciOldu) {
    double itki = 0.0;
    double efektifGuc = p->maxGucWatt * gucCarpani * ortamGucCarpani(p);
    double efektifItki = p->maxItkiN * gucCarpani;

    if (patinajOldu) *patinajOldu = 0;
    if (kesiciOldu) *kesiciOldu = 0;

    if (p->motorTipi == MOTOR_IYON_UZAY) return efektifItki;

    if (p->motorTipi == MOTOR_ROKET) {
        double altIrtifaFaktoru = 1.0;
        if (p->ortamTipi == ORTAM_HAVA) {
            double basincOrani = p->akiskanYogunlugu / NSA_HAVA_YOGUNLUGU;
            altIrtifaFaktoru = 1.0 + 0.12 * (1.0 - basincOrani);
        }
        return efektifItki * altIrtifaFaktoru;
    }

    if (p->motorTipi == MOTOR_JET_TURBOFAN) {
        double yogunlukOrani = (p->ortamTipi == ORTAM_HAVA) ? (p->akiskanYogunlugu / NSA_HAVA_YOGUNLUGU) : 1.0;
        double mach = (p->sesHiziMs > 1.0) ? (hizMs / p->sesHiziMs) : 0.0;
        double ramEtkisi = 1.0 + 0.18 * mach * mach;
        if (ramEtkisi > 1.65) ramEtkisi = 1.65;
        return efektifItki * pow(yogunlukOrani, 0.85) * ramEtkisi;
    }

    if (p->ortamTipi == ORTAM_RAY) {
        double vEfektif = (hizMs < 2.0) ? 2.0 : hizMs;
        double gucItkisi = (efektifGuc * p->aktarmaVerimi) / vEfektif;
        itki = (p->maxItkiN > 0.0 && gucItkisi > efektifItki) ? efektifItki : gucItkisi;

        if (p->motorTipi != MOTOR_MAGLEV) {
            double kutle = toplamAracKutlesi(p);
            double rayTutunmaLimiti = p->rayAdhezyonMu * kutle * p->yercekimi * p->onAgirlikOrani;
            if (itki > rayTutunmaLimiti) {
                itki = rayTutunmaLimiti;
                if (patinajOldu) *patinajOldu = 1;
            }
        }
        return itki;
    }

    if (p->motorTipi == MOTOR_PERVANE_SAFT || p->ortamTipi != ORTAM_KARA) {
        double vEfektif = (hizMs < 3.0) ? 3.0 : hizMs;
        double statikItkiLimiti = (efektifGuc * p->aktarmaVerimi) / 3.0;
        itki = (efektifGuc * p->aktarmaVerimi) / vEfektif;
        return (itki > statikItkiLimiti) ? statikItkiLimiti : itki;
    }

    if (p->sanzimanAktif && p->ortamTipi == ORTAM_KARA) {
        int vIdx = (aktifVites < 0) ? 0 : ((aktifVites >= p->vitesSayisi) ? (p->vitesSayisi - 1) : aktifVites);
        double toplamOran = p->vitesOranlari[vIdx] * p->diferansiyelOrani;
        double rDyn = dinamikEfektifYaricap(p->temelYukluYaricap, hizMs, p->sogukLastikBar);
        double mekanikRpm = (hizMs * toplamOran) / (rDyn * RPM_TO_RAD_S * (1.0 - p->boylamsalKaymaOrani));
        double kalkisTabanRpm = (vIdx == 0 && p->launchRpm > p->rolantiRpm) ? p->launchRpm : p->rolantiRpm;
        double efektifRpm = (vIdx == 0 && mekanikRpm < kalkisTabanRpm) ? kalkisTabanRpm : mekanikRpm;
        double tork, turboDolum = 1.0;

        if (mekanikRpm > p->kesiciRpm) {
            if (kesiciOldu) *kesiciOldu = 1;
            return 0.0;
        }

        if (p->motorTipi != MOTOR_ELEKTRIKLI && p->turboDolumSuresi > 0.01 && gecenSureS >= 0.0) {
            double launchOnDolum = (p->launchRpm > p->rolantiRpm + 400.0) ? 0.85 : 0.55;
            turboDolum = launchOnDolum + (1.0 - launchOnDolum) * (1.0 - exp(-gecenSureS / p->turboDolumSuresi));
        }

        tork = motorTorkuHesapla(p, efektifRpm, gucCarpani * ortamGucCarpani(p) * turboDolum);
        itki = ((tork * toplamOran * p->aktarmaVerimi) / rDyn) - (p->calkantiKatsayisi * hizMs);
        if (itki < 0.0) itki = 0.0;
    } else {
        double vEfektif = (hizMs < 1.5) ? 1.5 : hizMs;
        itki = ((efektifGuc * p->aktarmaVerimi) / vEfektif) - (p->calkantiKatsayisi * hizMs);
        if (itki < 0.0) itki = 0.0;
    }

    if (p->ortamTipi == ORTAM_KARA && p->cekisAktif) {
        double kutle = toplamAracKutlesi(p);
        double egimRad = atan(p->egimYuzde / 100.0);
        double ruzgarMs = p->ruzgarKmh / 3.6;
        double bagilHiz = hizMs + ruzgarMs;
        double normalToplam = (kutle * p->yercekimi * cos(egimRad)) -
                              (0.5 * p->akiskanYogunlugu * p->clKatsayisi * p->referansAlan * bagilHiz * fabs(bagilHiz));
        double transferOrani = (p->dingilMesafesi > 0.1) ? (p->cogYukseklik / p->dingilMesafesi) : 0.0;
        double egimTransferi = kutle * p->yercekimi * sin(egimRad) * transferOrani;
        double tahminiIvme = (itki > 0.0) ? (itki / kutle) : 0.0;
        double ivmeTransferi = kutle * tahminiIvme * transferOrani;
        double efektifMu = p->surtunmeMu * lastikBasincMuCarpani(p->sogukLastikBar);
        double cekisLimiti;

        if (normalToplam < 0.0) normalToplam = 0.0;
        if (p->cekisTipi == 1) {
            double onYuk = (normalToplam * p->onAgirlikOrani) - egimTransferi - ivmeTransferi;
            cekisLimiti = (onYuk > 0.0) ? (efektifMu * onYuk) : 0.0;
        } else if (p->cekisTipi == 2) {
            double arkaYuk = (normalToplam * (1.0 - p->onAgirlikOrani)) + egimTransferi + ivmeTransferi;
            cekisLimiti = (arkaYuk > 0.0) ? (efektifMu * arkaYuk) : 0.0;
        } else {
            cekisLimiti = efektifMu * normalToplam;
        }

        if (itki > cekisLimiti) {
            itki = cekisLimiti;
            if (patinajOldu) *patinajOldu = 1;
        }
    }

    return itki;
}
