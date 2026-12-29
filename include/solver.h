#ifndef RUZGAR_GULU_SOLVER_H
#define RUZGAR_GULU_SOLVER_H

#include "types.h"

VmaxSonuc vmaxCoz(const AracProfil *p, double gucCarpani);
double anlikIvmeHesapla(const AracProfil *p, double hizMs, double anlikKutle,
                        int aktifVites, double gecenSureS, int vitesDegisiyor);
double esikOrani(double a0, double a1, double esik);
void hizlanmaSimulasyonu(const AracProfil *p, double maksSureS, double dt, ZamanSerisiSonuc *son);
FrenSonuc frenSimulasyonu(const AracProfil *p, double baslangicHizKmh, double hedefHizKmh);
TuketimSonuc tuketimHesapla(const AracProfil *p, double hizKmh);
double virajHiziHesapla(const AracProfil *p, double yaricapM);

#endif /* RUZGAR_GULU_SOLVER_H */
