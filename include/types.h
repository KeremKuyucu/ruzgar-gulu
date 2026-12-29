#ifndef RUZGAR_GULU_TYPES_H
#define RUZGAR_GULU_TYPES_H

/* =========================================================================
 * Sistem: Ruzgar Gulu | Surum: v0.1.0 (Ch & GCC Uyumlu)
 * Surum Kurali: Buyuk degisiklik +0.0.1 | Kucuk hata duzeltmesi +0.0.0.1
 * ========================================================================= */
#define SISTEM_ADI            "Ruzgar Gulu"
#define SISTEM_SURUM          "v0.1.0"
#define PROFIL_SURUM          10

#define RENK_SIFIRLA          "\033[0m"
#define RENK_BASLIK           "\033[1;36m"
#define RENK_SORU             "\033[1;33m"
#define RENK_YANIT            "\033[1;32m"
#define RENK_BILGI            "\033[0;37m"
#define RENK_UYARI            "\033[1;31m"
#define RENK_SAYAC            "\033[0;35m"

#define ACIL_CIKIS_KODU       "E000000"
#define ATLA_KODU             "ATLA000000"
#define SON_DEGER_DOSYA       "son_degerler_rg.cfg"
#define PROFIL_LISTE_DOSYA    "kullanici_profilleri_rg.txt"
#define ACIL_YEDEK_DOSYA      "acil_yedek_rg.txt"
#define LOG_DOSYA             "ruzgar_gulu_log.txt"

#define VARSAYILAN_TIMEOUT_SN 75

#define NSA_HAVA_YOGUNLUGU    1.225
#define NKA_YERCEKIMI         9.80665
#define ASFALT_CRR            0.013
#define REF_LASTIK_BAR        2.40
#define PI                    3.14159265358979323846
#define RPM_TO_RAD_S          0.10471975511965977462
#define MAX_VITES             10
#define MAX_GOREV             10
#define MAX_HAZIR_PROFIL      48
#define SAYISAL_UST_SINIR     1e100

/* Hava araci kalkis modeli */
#define HAVA_CL_MAX           1.80
#define HAVA_KALKIS_CL        (HAVA_CL_MAX / 1.44)
#define HAVA_CL_YER           0.30

/* Birim Donusumleri */
#define PS_TO_WATT            735.49875
#define HP_TO_WATT            745.69987
#define KW_TO_WATT            1000.0
#define BAR_TO_PSI            14.5037738

/* Tuketim ve Viraj Modeli */
#define BENZIN_YOGUNLUK_KG_L  0.745
#define DIZEL_YOGUNLUK_KG_L   0.835
#define BENZIN_CO2_KG_L       2.31
#define DIZEL_CO2_KG_L        2.68
#define SEYIR_BSFC_OTOMOBIL   1.15    /* Sabit hizda kismi yuk: en dusuk BSFC carpani */
#define SEYIR_BSFC_AGIR       1.05
#define VIRAJ_YARICAP_M       100.0

/* Calisma Modlari */
#define MOD_HAZIR             1
#define MOD_BASIT             2
#define MOD_ORTA              3
#define MOD_MANUEL            4

/* Ortam Tipleri */
#define ORTAM_KARA            1
#define ORTAM_HAVA            2
#define ORTAM_RAY             3
#define ORTAM_DENIZ_USTU      4
#define ORTAM_DENIZ_ALTI      5
#define ORTAM_UZAY            6

/* Alt Arac Turleri (Ortam Icindeki Kategoriler) */
#define ALTTUR_KARA_ICE       1
#define ALTTUR_KARA_EV        2
#define ALTTUR_KARA_AGIR      3

#define ALTTUR_HAVA_JET       1
#define ALTTUR_HAVA_PERV      2
#define ALTTUR_HAVA_ROKET     3

#define ALTTUR_RAY_YHT        1
#define ALTTUR_RAY_MAGLEV     2
#define ALTTUR_RAY_YUK        3

#define ALTTUR_SU_USTU        1
#define ALTTUR_SU_ALTI        2

#define ALTTUR_UZAY_ROKET     1
#define ALTTUR_UZAY_IYON      2

/* Motor / Tahrik Tipleri */
#define MOTOR_ICTEN_YANMALI   1
#define MOTOR_ELEKTRIKLI      2
#define MOTOR_JET_TURBOFAN    3
#define MOTOR_ROKET           4
#define MOTOR_PERVANE_SAFT    5
#define MOTOR_MAGLEV          6
#define MOTOR_IYON_UZAY       7

typedef struct {
    char harf;
    const char *etiket;
    double deger;
} CokluOrnekSecenek;

typedef struct {
    double oswaldVerimi;
    double fadeTabanCarpani;
    double lastikBasincArtisBar;
    double ekSuKutlesiOrani;
    double rejeneratifFrenVerimi;
} ModelKatsayilari;

typedef struct {
    int surum;
    char ad[64];
    char ornekEtiket[64];
    int ortamTipi;
    int altTur;
    int motorTipi;

    /* Kutle ve Yakit / Batarya */
    double baslangicKutle;
    double yukKutlesi;
    double yakitKutlesi;
    double yakitDebisiKgS;
    double ozgulItkiIsp;
    double depoKapasiteLitreVeyaKwh;
    double bsfcMinG_kWh;
    double yakitYogunlukKgL;
    double yakitBirimFiyat;

    /* Guc ve Itki */
    double maxGucWatt;
    double maxItkiN;
    double aktarmaVerimi;
    double calkantiKatsayisi;
    double limitHizKmh;

    /* Aerodinamik / Hidrodinamik */
    double cd;
    double referansAlan;
    double clKatsayisi;
    double kanatAciklikOrani;
    double sesHiziMs;
    double yerSurtunmeKatsayisi;
    double islakYuzeyAlani;
    double suHattiBoyuMetre;
    double crr0;
    double sogukLastikBar;

    /* Rayli Sistem (Tren & Maglev) Davis Katsayilari */
    int vagonSayisi;
    double davisA_N;
    double davisB_NsM;
    double davisC_Ns2M2;
    double rayAdhezyonMu;
    double kurpYaricapiM;
    double maglevTepeSuruklemeN;
    double maglevGecisHiziMs;

    /* Ortam */
    double akiskanYogunlugu;
    double ortamSicaklikC;
    double ortamRakimM;
    double yercekimi;
    double egimYuzde;
    double ruzgarKmh;

    /* Sanziman & Motor Devri */
    int sanzimanAktif;
    int vitesSayisi;
    double vitesOranlari[MAX_VITES];
    double diferansiyelOrani;
    double temelYukluYaricap;
    double boylamsalKaymaOrani;
    double rolantiRpm;
    double launchRpm;
    double maxTorkNm;
    double torkBaslangicRpm;
    double torkBitisRpm;
    double maxGucRpm;
    double kesiciRpm;
    double redlineDropOrani;
    double vitesGecisSuresi;
    double turboDolumSuresi;

    /* Cekis, Lastik ve Fren */
    int cekisAktif;
    int cekisTipi;
    double surtunmeMu;
    double onAgirlikOrani;
    double cogYukseklik;
    double dingilMesafesi;
    double lastikHizEndeksiKmh;
    double maxFrenKuvvetiN;
    double frenTepkiSuresi;
    double brakeFadeKatsayisi;
} AracProfil;

typedef struct {
    double nihaiHizMs;
    double aeroMaksHizMs;
    double netTekerlekGucuVmaxWatt;
    double kayipAeroWatt;
    double kayipYuvarlanmaWatt;
    double kayipAktarmaWatt;
    double kayipCalkantiWatt;
    int vmaxKesiciSinirladi;
    int vmaxPatinajSinirladi;
    int vmaxDirencSinirladi;
    int lastikEndeksiSinirladi;
    int yazilimLimitoruSinirladi;
    int kesiciVitesNo;
    int ulasilanSonVites;
} VmaxSonuc;

typedef struct {
    double sureRolloutS;
    double sure0_60Kmh;
    double sure0_100Kmh;
    double sure0_200Kmh;
    double sure100_200Kmh;
    double sure0_300Kmh;
    double sure0_400m;
    double hiz400mKmh;
    double sure0_1000m;
    double hiz1000mKmh;
    double maxIvmeG;
    double sureKalkisS;
    double mesafeKalkisM;
    double hizKalkisKmh;
    double deltaVMs;
    double ulasilanSonHizKmh;
    double alinanToplamMesafeM;
} ZamanSerisiSonuc;

typedef struct {
    double frenMesafesiM;
    double frenSuresiS;
    double ortalamaYavaslamaG;
    double tepeYavaslamaG;
    double fadeCarpaniSon;
} FrenSonuc;

typedef struct {
    double miktar100Km;     /* Yakitlida L/100 km, elektriklide kWh/100 km */
    double menzilKm;        /* 0: tuketim olmadigi icin hesaplanamaz */
    double co2GKm;          /* Yalniz egzoz; elektriklide 0 */
} TuketimSonuc;

typedef struct {
    AracProfil aktifArac;
    AracProfil sonDeger;
    AracProfil hazirKutuphane[MAX_HAZIR_PROFIL];
    int hazirSayisi;
    ModelKatsayilari katsayilar;
    int profilHazir;
    int atlaAktif;
    int timeoutSaniye;
    unsigned int rngDurum;
} OturumDurumu;

extern OturumDurumu gOturum;

#endif /* RUZGAR_GULU_TYPES_H */
