#ifndef RUZGAR_GULU_PROFILES_H
#define RUZGAR_GULU_PROFILES_H

#include "types.h"

void varsayilanSonDegerBaslat(AracProfil *s);
void ortamVeAltTurSablonuAyarla(AracProfil *p, int ortamSecim, int altTurSecim);
void oturumBaslat(void);
void sonDegerKaydet(const AracProfil *p);
void kutuphaneyeEkle(const AracProfil *p);
void kutuphaneBaslat(void);
void kullaniciProfiliKutuphaneyeKaydet(const AracProfil *p);
int profilKaydetTxt(const AracProfil *p, const char *dosya);

#endif /* RUZGAR_GULU_PROFILES_H */
