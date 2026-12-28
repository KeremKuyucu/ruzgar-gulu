/* Yalnizca web derlemesine girer. WASI libc, fgets'ten once stdout'u
 * bosaltmayabilir; o zaman soru ekrana gelmeden program girdi bekler. */
#include <stdio.h>

/* 101: kullaniciya acik en erken oncelik. setvbuf, stdout'a yapilan ilk
 * yazmadan once cagrilmak zorunda; baska constructor'lar da yazabilir. */
__attribute__((constructor(101)))
static void stdoutTamponunuKapat(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
}
