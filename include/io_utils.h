#ifndef RUZGAR_GULU_IO_UTILS_H
#define RUZGAR_GULU_IO_UTILS_H

#include "types.h"

void konsolRenkHazirla(void);
void hataVerVeKapat(const char *mesaj);
void oturumLogYaz(const char *islem, const char *detay);
void metniTemizle(const char *girdi, char *cikti, int boyut);
void acilKontrol(const char *satir);
int atlaKomutuMu(const char *satir);
int ornekO_TusuMu(const char *satir);
int satirOkuGeriSayimli(char *tampon, int boyut, int timeoutSn);
double birimDonusturVeAyikla(const char *girdi, char **sonPtr);

double okuVOrnek(const char *soru, double varsayilan, const char *ornekNot,
                 double minD, double maxD, int minDahil, const char *hata);
double okuVCokluOrnek(const char *soru, double varsayilan,
                      const CokluOrnekSecenek *secenekler, int secenekSayisi,
                      double minD, double maxD, int minDahil, const char *hata);
int okuIntOrnek(const char *soru, int varsayilan, const char *ornekNot,
                int minD, int maxD, const char *hata);
char okuCharOrnek(const char *soru, char varsayilan,
                  const char *gecerliHarfler, const char *hata);
double okuLastikOrnek(const char *soru, double varsayilanYuksuzCap);
void okuMetinOrnek(const char *soru, const char *varsayilanMetin,
                   char *hedef, int boyut);

#endif /* RUZGAR_GULU_IO_UTILS_H */
