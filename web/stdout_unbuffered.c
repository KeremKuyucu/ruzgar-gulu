/* Yalnizca web derlemesine girer (bkz. scripts/build.mjs).
 *
 * WASI libc, stdin'den okumadan once stdout'u bosaltmayabilir; satir sonu
 * olmayan sorular ("Mod seciniz: ") ekrana gelmeden program girdi beklemeye
 * baslar. main'den once tamponlamayi kapatmak src/ dosyalarina dokunmadan
 * bunu onler. */
#include <stdio.h>

__attribute__((constructor)) static void stdoutTamponunuKapat(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
}
