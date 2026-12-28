#ifndef RUZGAR_GULU_PHYSICS_H
#define RUZGAR_GULU_PHYSICS_H

#include "types.h"

double toplamAracKutlesi(const AracProfil *p);
double atmosferHavaYogunluguHesapla(double sicaklikC, double basincPa, double bagilNemYuzde);
double ortamGucCarpani(const AracProfil *p);
double basincDuzeltmeliCrr(double crr0, double sogukBasincBar, double hizMs);
double lastikBasincMuCarpani(double sogukBasincBar);
double dinamikEfektifYaricap(double temelYukluYaricap, double hizMs, double sogukBasincBar);
double devirdenTamHizHesapla(double rpm, double toplamOran, double temelYukluYaricap,
                             double sogukBasincBar, double kaymaOrani);
double motorTorkuHesapla(const AracProfil *p, double rpm, double gucCarpani);
double toplamDirencHesapla(const AracProfil *p, double hizMs, double anlikKutle, double ekFrenCdA);
double anlikItkiKuvvetiHesapla(const AracProfil *p, double hizMs, int aktifVites,
                               double gecenSureS, double gucCarpani,
                               int *patinajOldu, int *kesiciOldu);

#endif /* RUZGAR_GULU_PHYSICS_H */
