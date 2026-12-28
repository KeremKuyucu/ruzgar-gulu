#ifndef RUZGAR_GULU_UI_H
#define RUZGAR_GULU_UI_H

#include "types.h"

void bilgiRehberiGoster(void);
const char *ortamAdiGetir(int ortamTipi);
const char *altTurAdiGetir(int ortamTipi, int altTur);
int altTurSecimiYap(int *ortamSecim);
void modBazliProfilDoldur(AracProfil *p, int modSecim, int ortamSecim, int altTurSecim);
void tamHesaplaVeRaporla(AracProfil *arac, int gorevNo, int toplamGorev, int veriNo);

#endif /* RUZGAR_GULU_UI_H */
