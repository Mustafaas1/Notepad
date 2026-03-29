/* Mini Notepad++ - Konsol Tabanli Metin Editoru
   Kocaeli Universitesi - Bilgisayar Muhendisligi
   Programlama Laboratuvari-II - Proje 1
   Windows Console API ile gelistirilmistir. Harici GUI kutuphanesi kullanilmamistir.
   Derleme: gcc main.c -o main.exe
   Calistirma: main.exe */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>
#include <conio.h>
#include <direct.h>

/* ---- Sabit Tanimlamalar ----
   Editorun bellek sinirlarini belirleyen degerler.
   Gerektiginde bu degerler degistirilerek kapasite arttirilabilir. */
#define MAKS_SATIR 10000
#define MAKS_SATIR_UZUNLUK 4096
#define MAKS_GERI_ALMA 5000
#define ARAC_Y 3
#define KENAR_G 6
#define DURUM_Y 1
#define MAKS_YOL_UZUNLUK 1024
#define MAKS_DY_OGE 500

/* Konsol renk bitleri OR islemiyle birlestirilir.
   BACKGROUND_ = arka plan, FOREGROUND_ = yazi rengi,
   INTENSITY = parlak ton */
// --- Renk sabitleri ---
#define RNK_ARAC (BACKGROUND_BLUE|BACKGROUND_GREEN|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE|FOREGROUND_INTENSITY)
#define RNK_ARAC_KISAYOL (BACKGROUND_BLUE|BACKGROUND_GREEN|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_INTENSITY)
#define RNK_SATIR_NO (FOREGROUND_RED|FOREGROUND_GREEN)
#define RNK_METIN (FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE)
#define RNK_DURUM (BACKGROUND_BLUE|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE|FOREGROUND_INTENSITY)
#define RNK_ARAMA (BACKGROUND_BLUE|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE|FOREGROUND_INTENSITY)
#define RNK_AKTIF_ESLESME (BACKGROUND_GREEN|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE|FOREGROUND_INTENSITY)
#define RNK_SECIM (BACKGROUND_RED|BACKGROUND_GREEN|FOREGROUND_BLUE)
#define RNK_DY_SECIM (BACKGROUND_BLUE|BACKGROUND_INTENSITY|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE|FOREGROUND_INTENSITY)
#define RNK_DY_BASLIK (BACKGROUND_GREEN|FOREGROUND_RED|FOREGROUND_GREEN|FOREGROUND_BLUE|FOREGROUND_INTENSITY)
#define RNK_AYIRICI (BACKGROUND_BLUE|BACKGROUND_GREEN|FOREGROUND_BLUE)

// --- Undo eylem tipleri ---
/* Geri alma tiplerini tanimlayan enum.
   Her duzenleme islemi icin bir tip atanir:
   GA_KARAKTER_EKLE: Tek karakter ekleme
   GA_KARAKTER_SIL: Tek karakter silme
   GA_YENI_SATIR: Enter ile yeni satir
   GA_SATIR_SIL: Satir birlestirme
   GA_TUMUNU_DEGISTIR: Toplu degistirme
   GA_SECIM_SIL: Secili alan silme
   GA_YAPISTIR: Yapistirma islemi
   GA_KELIME_SIL: Kelime silme */
enum GeriAlmaTipi { GA_KARAKTER_EKLE, GA_KARAKTER_SIL, GA_YENI_SATIR, GA_SATIR_SIL, GA_TUMUNU_DEGISTIR, GA_SECIM_SIL, GA_YAPISTIR, GA_KELIME_SIL };

typedef struct {
/* Geri alma tiplerini tanimlayan enum.
   Her duzenleme islemi icin bir tip atanir:
   GA_KARAKTER_EKLE: Tek karakter ekleme
   GA_KARAKTER_SIL: Tek karakter silme
   GA_YENI_SATIR: Enter ile yeni satir
   GA_SATIR_SIL: Satir birlestirme
   GA_TUMUNU_DEGISTIR: Toplu degistirme
   GA_SECIM_SIL: Secili alan silme
   GA_YAPISTIR: Yapistirma islemi
   GA_KELIME_SIL: Kelime silme */
    enum GeriAlmaTipi type;
    int row, col;
    wchar_t ch;
    wchar_t *text;       // dinamik metin (serbest birakilmali)
    wchar_t **eski_satirlar;  // replace_all icin eski satirlar
    int eski_satir_sayisi;
    int bitis_satir, bitis_sutun;
/* Bir geri alma eyleminin tum bilgilerini tutan yapi.
   type: Eylem tipi (enum), row/col: Konum, ch: Karakter,
   text: Cok karakterli metin (malloc ile ayrilir, serbest birakilmali),
   eski_satirlar: Toplu degistirmede eski metin yedegi */
} GeriAlmaEylemi;

// --- Satir veri yapisi (dinamik wchar_t dizisi) ---
typedef struct {
    wchar_t *data;
    int len;
    int cap;
/* Tek bir satiri temsil eden dinamik dizi yapisi.
   data: Karakter dizisi (wchar_t), len: Mevcut uzunluk, cap: Kapasite.
   Kapasite dolunca otomatik olarak buyutulur (realloc). */
} Satir;

// --- Editor durumu ---
typedef struct {
    Satir lines[MAKS_SATIR];
    int satir_sayisi;
    int imlec_satir, imlec_sutun;
    int kaydir_satir, kaydir_sutun;
    wchar_t dosya_adi[MAKS_YOL_UZUNLUK];
    int modified;
    int running;
    // Undo
    GeriAlmaEylemi geri_alma_yigini[MAKS_GERI_ALMA];
    int geri_alma_sayisi;
    // Clipboard
    wchar_t pano[MAKS_SATIR_UZUNLUK * 100];
    // Secim
    int sec_baslangic_satir, sec_baslangic_sutun;
    int sec_bitis_satir, sec_bitis_sutun;
    int seciliyor;
    int secim_var;
    // Arama
    int arama_satirlari[MAKS_SATIR];
    int arama_sutunlari[MAKS_SATIR];
    int arama_uzunluklari[MAKS_SATIR];
    int arama_sayisi;
    int arama_indeks;
    wchar_t arama_terimi[256];
    int arama_aktif;
    // Mod
    int mode; // 0=EDIT,1=SEARCH,2=NAVIGATE,3=REPLACE,4=FILE_OPEN,5=FILE_SAVE
    wchar_t durum_mesaji[256];
    wchar_t girdi_tampon[256];
    int girdi_uzunluk;
    int degistir_adim;
    wchar_t degistir_bul[256];
    wchar_t degistir_yeni[256];
    // Dosya yoneticisi
    wchar_t dy_yol[MAKS_YOL_UZUNLUK];
    wchar_t dy_ogeler[MAKS_DY_OGE][MAKS_YOL_UZUNLUK];
    int dy_klasor_mu[MAKS_DY_OGE];
    int dy_oge_sayisi;
    int dy_indeks;
    wchar_t dy_girdi[256];
    int dy_girdi_uzunluk;
    // Konsol
    HANDLE hOut, hIn;
    int ekran_g, ekran_y;
/* Editorun tum durumunu tutan ana yapi.
   Tum satirlar, imlec konumu, kaydinma, arama durumu,
   dosya yoneticisi bilgileri burada saklanir. */
} Editor;

/* Global editor nesnesi. Program boyunca tek bir editor kullanilir. */
static Editor ed;

/* =================================================================
   SATIR VERI YAPISI ISLEMLERI
   Her satir dinamik bir wchar_t dizisidir.
   Asagidaki fonksiyonlar satir uzerinde temel islemleri yapar.
   ================================================================= */
// --- Satir fonksiyonlari ---
/* Yeni bir satir nesnesi olusturur. 128 karakterlik bos alan ayirir. */
void satir_baslat(Satir *l) { l->cap = 128; l->len = 0; l->data = (wchar_t*)calloc(l->cap, sizeof(wchar_t)); }
/* Satirin bellegini serbest birakir (free). */
void satir_serbest(Satir *l) { if(l->data) free(l->data); l->data=NULL; l->len=0; l->cap=0; }
/* Satirda en az 'need' karakter icin yer olmasini garanti eder.
   Gerekirse bellek buyutulur (realloc). */
void satir_kapasite(Satir *l, int need) {
    if(need >= l->cap) { l->cap = need*2+64; l->data = (wchar_t*)realloc(l->data, l->cap*sizeof(wchar_t)); }
}
/* Satirin 'pos' konumuna bir karakter ekler.
   Sonraki karakterler saga kaydirilir (memmove). */
void satir_ekle(Satir *l, int pos, wchar_t ch) {
    if(pos < 0) pos = 0;
    if(pos > l->len) pos = l->len;
    satir_kapasite(l, l->len+1);
    memmove(&l->data[pos+1], &l->data[pos], (l->len - pos)*sizeof(wchar_t));
    l->data[pos] = ch; l->len++;
}
/* Satirdan 'pos' konumundaki karakteri siler.
   Sonraki karakterler sola kaydirilir. */
void satir_karakter_sil(Satir *l, int pos) {
    if(pos < 0 || pos >= l->len) return;
    memmove(&l->data[pos], &l->data[pos+1], (l->len - pos - 1)*sizeof(wchar_t));
    l->len--;
}
/* Satirin icerigini verilen metinle degistirir. */
void satir_ayarla(Satir *l, const wchar_t *s, int slen) {
    satir_kapasite(l, slen); memcpy(l->data, s, slen*sizeof(wchar_t)); l->len = slen;
}
/* Kaynak satiri (src) hedef satirin (dst) sonuna ekler. */
void satir_birlesik(Satir *dst, Satir *src) {
    satir_kapasite(dst, dst->len + src->len);
    memcpy(&dst->data[dst->len], src->data, src->len*sizeof(wchar_t)); dst->len += src->len;
}
/* Satiri null-sonlandirmali wchar_t* stringine cevirir.
   Dondurulen bellek free() ile serbest birakilmali! */
wchar_t* satir_metne(Satir *l) {
    wchar_t *s = (wchar_t*)malloc((l->len+1)*sizeof(wchar_t));
    memcpy(s, l->data, l->len*sizeof(wchar_t)); s[l->len] = 0; return s;
}

/* =================================================================
   KONSOL API YARDIMCI FONKSIYONLARI
   Windows Console API ile ekran islemleri yapan fonksiyonlar.
   ================================================================= */
// --- Konsol yardimcilari ---
/* Konsol penceresinin mevcut genislik ve yuksekligini okur. */
void konsol_boyutu_al(void) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    GetConsoleScreenBufferInfo(ed.hOut, &info);
    ed.ekran_g = info.srWindow.Right - info.srWindow.Left + 1;
    ed.ekran_y = info.srWindow.Bottom - info.srWindow.Top + 1;
}
/* Konsol imlecini belirtilen satir ve sutuna tasir. */
void imlec_ayarla(int row, int col) {
    COORD c = {(SHORT)col, (SHORT)row}; SetConsoleCursorPosition(ed.hOut, c);
}
/* Yazi rengini ve arka plan rengini ayarlar. */
void renk_ayarla(WORD attr) { SetConsoleTextAttribute(ed.hOut, attr); }
/* Tum ekrani bosluklarla doldurup imleci (0,0)'a tasir. */
void ekrani_temizle(void) {
    DWORD written; COORD c = {0,0};
    konsol_boyutu_al();
    DWORD sz = ed.ekran_g * ed.ekran_y;
    FillConsoleOutputCharacterW(ed.hOut, L' ', sz, c, &written);
    FillConsoleOutputAttribute(ed.hOut, RNK_METIN, sz, c, &written);
    imlec_ayarla(0,0);
}
/* Belirtilen konuma renkli metin yazar. */
void konumda_yaz(int row, int col, const wchar_t *text, WORD attr) {
    imlec_ayarla(row, col); renk_ayarla(attr);
    DWORD written; WriteConsoleW(ed.hOut, text, (DWORD)wcslen(text), &written, NULL);
}
/* Belirtilen satiri verilen karakterle doldurur. */
void satir_doldur(int row, int col, int width, wchar_t ch, WORD attr) {
    COORD c = {(SHORT)col, (SHORT)row}; DWORD written;
    FillConsoleOutputCharacterW(ed.hOut, ch, width, c, &written);
    FillConsoleOutputAttribute(ed.hOut, attr, width, c, &written);
}

// --- Editor baslatma ---
/* Editoru baslatir: tum degiskenleri sifirlar,
   konsol modlarini ayarlar, ilk bos satiri olusturur. */
void editor_baslat(void) {
    memset(&ed, 0, sizeof(ed));
    ed.hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    ed.hIn = GetStdHandle(STD_INPUT_HANDLE);
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    // UTF-16 konsol modu
    DWORD mode;
    GetConsoleMode(ed.hOut, &mode);
    SetConsoleMode(ed.hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    GetConsoleMode(ed.hIn, &mode);
    SetConsoleMode(ed.hIn, mode | ENABLE_WINDOW_INPUT);
    konsol_boyutu_al();
    // Ilk satiri olustur
    satir_baslat(&ed.lines[0]);
    ed.satir_sayisi = 1;
    ed.running = 1;
    ed.sec_baslangic_satir = ed.sec_baslangic_sutun = -1;
    ed.sec_bitis_satir = ed.sec_bitis_sutun = -1;
    _wgetcwd(ed.dy_yol, MAKS_YOL_UZUNLUK);
}

/* =================================================================
   GERI ALMA (UNDO) YARDIMCI FONKSIYONLARI
   Duzenleme islemlerini yigina ekleyen fonksiyonlar.
   Yigin dolunca en eski eylem atilir (FIFO benzeri).
   ================================================================= */
// --- Undo yardimcilari ---
/* Geri alma tiplerini tanimlayan enum.
   Her duzenleme islemi icin bir tip atanir:
   GA_KARAKTER_EKLE: Tek karakter ekleme
   GA_KARAKTER_SIL: Tek karakter silme
   GA_YENI_SATIR: Enter ile yeni satir
   GA_SATIR_SIL: Satir birlestirme
   GA_TUMUNU_DEGISTIR: Toplu degistirme
   GA_SECIM_SIL: Secili alan silme
   GA_YAPISTIR: Yapistirma islemi
   GA_KELIME_SIL: Kelime silme */
/* Tek karakterli bir eylemi geri alma yiginina ekler. */
void geri_alma_ekle(enum GeriAlmaTipi type, int row, int col, wchar_t ch) {
    if(ed.geri_alma_sayisi >= MAKS_GERI_ALMA) { /* eski eylemleri at */ for(int i=0;i<MAKS_GERI_ALMA-1;i++) { if(ed.geri_alma_yigini[i].text) free(ed.geri_alma_yigini[i].text); ed.geri_alma_yigini[i]=ed.geri_alma_yigini[i+1]; } ed.geri_alma_sayisi--; }
    GeriAlmaEylemi *a = &ed.geri_alma_yigini[ed.geri_alma_sayisi++];
    memset(a, 0, sizeof(GeriAlmaEylemi));
    a->type = type; a->row = row; a->col = col; a->ch = ch;
}
/* Geri alma tiplerini tanimlayan enum.
   Her duzenleme islemi icin bir tip atanir:
   GA_KARAKTER_EKLE: Tek karakter ekleme
   GA_KARAKTER_SIL: Tek karakter silme
   GA_YENI_SATIR: Enter ile yeni satir
   GA_SATIR_SIL: Satir birlestirme
   GA_TUMUNU_DEGISTIR: Toplu degistirme
   GA_SECIM_SIL: Secili alan silme
   GA_YAPISTIR: Yapistirma islemi
   GA_KELIME_SIL: Kelime silme */
/* Cok karakterli bir eylemi (metin ile birlikte) geri alma yiginina ekler. */
void geri_alma_metin_ekle(enum GeriAlmaTipi type, int row, int col, int erow, int ecol, const wchar_t *text) {
    if(ed.geri_alma_sayisi >= MAKS_GERI_ALMA) { for(int i=0;i<MAKS_GERI_ALMA-1;i++) { if(ed.geri_alma_yigini[i].text) free(ed.geri_alma_yigini[i].text); ed.geri_alma_yigini[i]=ed.geri_alma_yigini[i+1]; } ed.geri_alma_sayisi--; }
    GeriAlmaEylemi *a = &ed.geri_alma_yigini[ed.geri_alma_sayisi++];
    memset(a, 0, sizeof(GeriAlmaEylemi));
    a->type = type; a->row = row; a->col = col; a->bitis_satir = erow; a->bitis_sutun = ecol;
    if(text) { a->text = _wcsdup(text); }
}

/* =================================================================
   SATIR EKLEME VE SILME
   Satirlar dizisini yoneten fonksiyonlar.
   Ekleme: Mevcut satirlari asagi kaydirir.
   Silme: Satiri serbest birakir ve ustteki satirlari kaydirir.
   ================================================================= */
// --- Satir ekleme/silme ---
void satir_araya_ekle(int idx) {
    if(ed.satir_sayisi >= MAKS_SATIR) return;
    for(int i = ed.satir_sayisi; i > idx; i--) ed.lines[i] = ed.lines[i-1];
    memset(&ed.lines[idx], 0, sizeof(Satir));
    satir_baslat(&ed.lines[idx]);
    ed.satir_sayisi++;
}
void satir_sil(int idx) {
    if(idx < 0 || idx >= ed.satir_sayisi) return;
    satir_serbest(&ed.lines[idx]);
    for(int i = idx; i < ed.satir_sayisi-1; i++) ed.lines[i] = ed.lines[i+1];
    ed.satir_sayisi--;
    if(ed.satir_sayisi == 0) { satir_baslat(&ed.lines[0]); ed.satir_sayisi = 1; }
}

/* =================================================================
   METIN DUZENLEME ISLEMLERI
   Karakter ekleme, satir bolumleme, silme islemleri.
   Her islem geri alma yiginina kaydedilir.
   ================================================================= */
// --- Metin duzenleme ---
/* Imlec konumuna tek karakter ekler ve imleci ilerletir. */
void ed_karakter_ekle(wchar_t ch) {
    satir_ekle(&ed.lines[ed.imlec_satir], ed.imlec_sutun, ch);
    geri_alma_ekle(GA_KARAKTER_EKLE, ed.imlec_satir, ed.imlec_sutun, ch);
    ed.imlec_sutun++; ed.modified = 1;
}
/* Enter: Mevcut satiri imlec konumundan ikiye boler. */
void ed_yeni_satir(void) {
    int row = ed.imlec_satir, col = ed.imlec_sutun;
    Satir *cur = &ed.lines[row];
    satir_araya_ekle(row + 1);
    Satir *next = &ed.lines[row + 1];
    if(col < cur->len) { satir_ayarla(next, &cur->data[col], cur->len - col); cur->len = col; }
    geri_alma_ekle(GA_YENI_SATIR, row, col, 0);
    ed.imlec_satir++; ed.imlec_sutun = 0; ed.modified = 1;
}
/* Backspace: Imlecin solundaki karakteri siler.
   Satir basindaysa onceki satirla birlestirir. */
void ed_geri_sil(void) {
    if(ed.imlec_sutun > 0) {
        wchar_t ch = ed.lines[ed.imlec_satir].data[ed.imlec_sutun - 1];
        satir_karakter_sil(&ed.lines[ed.imlec_satir], ed.imlec_sutun - 1);
        ed.imlec_sutun--;
        geri_alma_ekle(GA_KARAKTER_SIL, ed.imlec_satir, ed.imlec_sutun, ch);
        ed.modified = 1;
    } else if(ed.imlec_satir > 0) {
        int new_col = ed.lines[ed.imlec_satir - 1].len;
        satir_birlesik(&ed.lines[ed.imlec_satir - 1], &ed.lines[ed.imlec_satir]);
        satir_sil(ed.imlec_satir);
        ed.imlec_satir--; ed.imlec_sutun = new_col;
        geri_alma_ekle(GA_SATIR_SIL, ed.imlec_satir, ed.imlec_sutun, 0);
        ed.modified = 1;
    }
}
/* Ctrl+Backspace: Imlecin solundaki kelimeyi toptan siler. */
void ed_kelime_sil(void) {
    if(ed.imlec_sutun == 0) { if(ed.imlec_satir > 0) ed_geri_sil(); return; }
    Satir *l = &ed.lines[ed.imlec_satir];
    int end = ed.imlec_sutun, col = end - 1;
    while(col > 0 && l->data[col-1] == L' ') col--;
    while(col > 0 && l->data[col-1] != L' ') col--;
    wchar_t buf[MAKS_SATIR_UZUNLUK]; int dlen = end - col;
    memcpy(buf, &l->data[col], dlen * sizeof(wchar_t)); buf[dlen] = 0;
    memmove(&l->data[col], &l->data[end], (l->len - end)*sizeof(wchar_t));
    l->len -= dlen; ed.imlec_sutun = col;
    geri_alma_metin_ekle(GA_KELIME_SIL, ed.imlec_satir, col, 0, 0, buf);
    ed.modified = 1;
}

/* =================================================================
   METIN SECIM ISLEMLERI
   Kullanici Ctrl+Yon veya Shift+Yon tuslariyla metin secer.
   Secilen metin kopyalanabilir, kesilebilir veya silinebilir.
   ================================================================= */
// --- Secim ---
int secim_var_mi(void) { return ed.secim_var && ed.sec_baslangic_satir >= 0; }
void secimi_temizle(void) { ed.secim_var = 0; ed.seciliyor = 0; ed.sec_baslangic_satir = ed.sec_baslangic_sutun = -1; ed.sec_bitis_satir = ed.sec_bitis_sutun = -1; }
void secim_sirala(int *sr, int *sc, int *er, int *ec) {
    *sr=ed.sec_baslangic_satir; *sc=ed.sec_baslangic_sutun; *er=ed.sec_bitis_satir; *ec=ed.sec_bitis_sutun;
    if(*sr > *er || (*sr == *er && *sc > *ec)) { int t; t=*sr;*sr=*er;*er=t; t=*sc;*sc=*ec;*ec=t; }
}
int secimde_mi(int row, int col) {
    if(!secim_var_mi()) return 0;
    int sr,sc,er,ec; secim_sirala(&sr,&sc,&er,&ec);
    if(row < sr || row > er) return 0;
    if(row == sr && row == er) return col >= sc && col < ec;
    if(row == sr) return col >= sc;
    if(row == er) return col < ec;
    return 1;
}
void secim_metni_al(wchar_t *out, int maxlen) {
    if(!secim_var_mi()) { out[0]=0; return; }
    int sr,sc,er,ec; secim_sirala(&sr,&sc,&er,&ec);
    int pos = 0;
    for(int r = sr; r <= er; r++) {
        Satir *l = &ed.lines[r];
        int start = (r == sr) ? sc : 0;
        int end = (r == er) ? ec : l->len;
        for(int c = start; c < end && pos < maxlen-2; c++) out[pos++] = l->data[c];
        if(r < er && pos < maxlen-2) out[pos++] = L'\n';
    }
    out[pos] = 0;
}
void secimi_sil(void) {
    if(!secim_var_mi()) return;
    int sr,sc,er,ec; secim_sirala(&sr,&sc,&er,&ec);
    wchar_t buf[MAKS_SATIR_UZUNLUK*10]; secim_metni_al(buf, MAKS_SATIR_UZUNLUK*10);
    geri_alma_metin_ekle(GA_SECIM_SIL, sr, sc, er, ec, buf);
    if(sr == er) {
        memmove(&ed.lines[sr].data[sc], &ed.lines[sr].data[ec], (ed.lines[sr].len-ec)*sizeof(wchar_t));
        ed.lines[sr].len -= (ec - sc);
    } else {
        Satir *first = &ed.lines[sr]; Satir *last = &ed.lines[er];
        int new_len = sc + (last->len - ec);
        satir_kapasite(first, new_len);
        memmove(&first->data[sc], &last->data[ec], (last->len - ec)*sizeof(wchar_t));
        first->len = new_len;
        for(int r = er; r > sr; r--) satir_sil(r);
    }
    ed.imlec_satir = sr; ed.imlec_sutun = sc; secimi_temizle(); ed.modified = 1;
}
/* Windows sistem panosuna metin kopyalar.
   OpenClipboard/SetClipboardData API'leri kullanilir. */
void sistem_panosuna_kopyala(const wchar_t *text) {
    if(OpenClipboard(NULL)) {
        EmptyClipboard();
        size_t len = wcslen(text) + 1;
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, len * sizeof(wchar_t));
        if(hMem) {
            memcpy(GlobalLock(hMem), text, len * sizeof(wchar_t));
            GlobalUnlock(hMem);
            SetClipboardData(CF_UNICODETEXT, hMem);
        }
        CloseClipboard();
    }
}
/* Windows sistem panosundan metin okur.
   Okunan metindeki \r karakterleri temizlenir. */
void sistem_panosundan_al(wchar_t *buf, int max_len) {
    if(OpenClipboard(NULL)) {
        HANDLE hData = GetClipboardData(CF_UNICODETEXT);
        if(hData) {
            wchar_t *pszText = (wchar_t*)GlobalLock(hData);
            if(pszText) {
                wcsncpy(buf, pszText, max_len - 1);
                buf[max_len - 1] = 0;
                wchar_t *rd = buf, *wr = buf;
                while(*rd) { if(*rd != L'\r') *wr++ = *rd; rd++; }
                *wr = 0;
                GlobalUnlock(hData);
            }
        }
        CloseClipboard();
    }
}
/* Secili metni panoya kopyalar (Ctrl+C). */
void secimi_kopyala(void) { if(!secim_var_mi()) return; secim_metni_al(ed.pano, MAKS_SATIR_UZUNLUK*100); sistem_panosuna_kopyala(ed.pano); wcscpy(ed.durum_mesaji, L"Kopyalandi!"); }
/* Secili metni panoya kopyalar ve siler (Ctrl+X). */
void secimi_kes(void) { if(!secim_var_mi()) return; secim_metni_al(ed.pano, MAKS_SATIR_UZUNLUK*100); sistem_panosuna_kopyala(ed.pano); secimi_sil(); wcscpy(ed.durum_mesaji, L"Kesildi!"); }
/* Panodan metin yapistirr (Ctrl+V).
   Yeni satir karakterleri icin satir bolme yapilir. */
void metin_yapistir(void) {
    sistem_panosundan_al(ed.pano, MAKS_SATIR_UZUNLUK*100);
    if(ed.pano[0] == 0) { wcscpy(ed.durum_mesaji, L"Pano bos!"); return; }
    if(secim_var_mi()) secimi_sil();
    geri_alma_metin_ekle(GA_YAPISTIR, ed.imlec_satir, ed.imlec_sutun, 0, 0, ed.pano);
    wchar_t *p = ed.pano;
    while(*p) {
        if(*p == L'\n') { ed_yeni_satir(); ed.geri_alma_sayisi--; /* pastede birlestir */ }
        else { satir_ekle(&ed.lines[ed.imlec_satir], ed.imlec_sutun, *p); ed.imlec_sutun++; }
        p++;
    }
    ed.modified = 1; wcscpy(ed.durum_mesaji, L"Yapistirildi!");
}

/* =================================================================
   ARAMA VE DEGISTIRME ISLEMLERI
   tumunu_bul: Tum metinde arama yapar, eslesmeleri kaydeder.
   eslesmeye_git: Belirli bir eslesmeye imleci tasir.
   tumunu_degistir: Bulunan tum eslesmeleri yeni metinle degistirir.
   ================================================================= */
// --- Arama ---
void tumunu_bul(const wchar_t *term) {
    ed.arama_sayisi = 0;
    int tlen = (int)wcslen(term); if(tlen == 0) return;
    for(int r = 0; r < ed.satir_sayisi; r++) {
        wchar_t *s = satir_metne(&ed.lines[r]);
        wchar_t *p = s; int off = 0;
        while((p = wcsstr(p, term)) != NULL) {
            if(ed.arama_sayisi < MAKS_SATIR) {
                ed.arama_satirlari[ed.arama_sayisi] = r;
                ed.arama_sutunlari[ed.arama_sayisi] = (int)(p - s);
                ed.arama_uzunluklari[ed.arama_sayisi] = tlen;
                ed.arama_sayisi++;
            }
            p++; off++;
        }
        free(s);
    }
}
int arama_eslesmesi_mi(int row, int col) {
    for(int i = 0; i < ed.arama_sayisi; i++)
        if(ed.arama_satirlari[i] == row && col >= ed.arama_sutunlari[i] && col < ed.arama_sutunlari[i] + ed.arama_uzunluklari[i]) return i;
    return -1;
}
void eslesmeye_git(int idx) {
    if(ed.arama_sayisi == 0) return;
    idx = ((idx % ed.arama_sayisi) + ed.arama_sayisi) % ed.arama_sayisi;
    ed.arama_indeks = idx;
    ed.imlec_satir = ed.arama_satirlari[idx]; ed.imlec_sutun = ed.arama_sutunlari[idx];
}
void tumunu_degistir(const wchar_t *find, const wchar_t *repl) {
    int flen = (int)wcslen(find), rlen = (int)wcslen(repl);
    if(flen == 0) return;
    int count = 0;
    for(int r = 0; r < ed.satir_sayisi; r++) {
        wchar_t *s = satir_metne(&ed.lines[r]);
        if(wcsstr(s, find)) {
            wchar_t buf[MAKS_SATIR_UZUNLUK*4]; int bpos = 0;
            wchar_t *p = s;
            while(*p) {
                if(wcsncmp(p, find, flen) == 0) {
                    memcpy(&buf[bpos], repl, rlen*sizeof(wchar_t)); bpos += rlen; p += flen; count++;
                } else { buf[bpos++] = *p++; }
            }
            satir_ayarla(&ed.lines[r], buf, bpos);
        }
        free(s);
    }
    ed.modified = 1; ed.arama_aktif = 0; ed.arama_sayisi = 0;
    swprintf(ed.durum_mesaji, 255, L"%d eslesme degistirildi!", count);
}

/* =================================================================
   DOSYA ISLEMLERI
   dosya_ac: UTF-8 dosyayi okuyarak editore yukler.
   dosya_kaydet: Mevcut metni UTF-8 olarak dosyaya yazar.
   ================================================================= */
// --- Dosya islemleri ---
void dosya_ac(const wchar_t *path) {
    FILE *f = _wfopen(path, L"r,ccs=UTF-8");
    if(!f) { wcscpy(ed.durum_mesaji, L"Dosya acilamadi!"); return; }
    for(int i=0;i<ed.satir_sayisi;i++) satir_serbest(&ed.lines[i]);
    ed.satir_sayisi = 0;
    wchar_t buf[MAKS_SATIR_UZUNLUK];
    while(fgetws(buf, MAKS_SATIR_UZUNLUK, f)) {
        int len = (int)wcslen(buf);
        while(len > 0 && (buf[len-1]==L'\n'||buf[len-1]==L'\r')) len--;
        if(ed.satir_sayisi >= MAKS_SATIR) break;
        satir_baslat(&ed.lines[ed.satir_sayisi]);
        satir_ayarla(&ed.lines[ed.satir_sayisi], buf, len);
        ed.satir_sayisi++;
    }
    fclose(f);
    if(ed.satir_sayisi == 0) { satir_baslat(&ed.lines[0]); ed.satir_sayisi = 1; }
    wcscpy(ed.dosya_adi, path); ed.imlec_satir=ed.imlec_sutun=ed.kaydir_satir=ed.kaydir_sutun=0;
    ed.modified=0; ed.geri_alma_sayisi=0; secimi_temizle();
    wcscpy(ed.durum_mesaji, L"Dosya acildi!");
}
void dosya_kaydet(const wchar_t *path) {
    FILE *f = _wfopen(path, L"w,ccs=UTF-8");
    if(!f) { wcscpy(ed.durum_mesaji, L"Kaydedilemedi!"); return; }
    for(int i=0;i<ed.satir_sayisi;i++) {
        wchar_t *s = satir_metne(&ed.lines[i]);
        fwprintf(f, L"%s", s); if(i < ed.satir_sayisi-1) fwprintf(f, L"\n");
        free(s);
    }
    fclose(f); wcscpy(ed.dosya_adi, path); ed.modified = 0;
    wcscpy(ed.durum_mesaji, L"Kaydedildi!");
}

/* =================================================================
   GERI ALMA (CTRL+Z)
   Yigindan son eylemi cikarip tersini uygular.
   Her eylem tipinin kendine ozgu geri alma mantigi vardir.
   ================================================================= */
// --- Undo ---
void undo(void) {
    if(ed.geri_alma_sayisi == 0) { wcscpy(ed.durum_mesaji, L"Geri alinacak islem yok!"); return; }
    GeriAlmaEylemi *a = &ed.geri_alma_yigini[--ed.geri_alma_sayisi];
    switch(a->type) {
        case GA_KARAKTER_EKLE:
            satir_karakter_sil(&ed.lines[a->row], a->col);
            ed.imlec_satir=a->row; ed.imlec_sutun=a->col; break;
        case GA_KARAKTER_SIL:
            satir_ekle(&ed.lines[a->row], a->col, a->ch);
            ed.imlec_satir=a->row; ed.imlec_sutun=a->col+1; break;
        case GA_YENI_SATIR:
            if(a->row+1 < ed.satir_sayisi) {
                satir_birlesik(&ed.lines[a->row], &ed.lines[a->row+1]);
                satir_sil(a->row+1);
            }
            ed.imlec_satir=a->row; ed.imlec_sutun=a->col; break;
        case GA_SATIR_SIL: {
            Satir *l = &ed.lines[a->row];
            satir_araya_ekle(a->row+1);
            if(a->col < l->len) {
                satir_ayarla(&ed.lines[a->row+1], &l->data[a->col], l->len - a->col);
                l->len = a->col;
            }
            ed.imlec_satir=a->row+1; ed.imlec_sutun=0; break;
        }
        case GA_KELIME_SIL: case GA_SECIM_SIL: {
            if(!a->text) break;
            // Metni geri ekle
            int r = a->row, c = a->col;
            wchar_t *p = a->text;
            while(*p) {
                if(*p == L'\n') {
                    Satir *cur = &ed.lines[r];
                    satir_araya_ekle(r+1);
                    if(c < cur->len) { satir_ayarla(&ed.lines[r+1], &cur->data[c], cur->len-c); cur->len = c; }
                    r++; c = 0;
                } else { satir_ekle(&ed.lines[r], c, *p); c++; }
                p++;
            }
            if(a->type == GA_SECIM_SIL) { ed.imlec_satir=a->bitis_satir; ed.imlec_sutun=a->bitis_sutun; }
            else { ed.imlec_satir = r; ed.imlec_sutun = c; }
            break;
        }
        case GA_YAPISTIR: {
            if(!a->text) break;
            // Yapistirilan metni sil
            int len = (int)wcslen(a->text);
            int sr = a->row, sc = a->col;
            // Basit yaklasim: imlec_satir/col dan geriye dogit paste uzunlugu kadar sil
            // Yeniden hesapla
            int nlcount = 0; for(int i=0;i<len;i++) if(a->text[i]==L'\n') nlcount++;
            if(nlcount == 0) {
                int plen = len;
                memmove(&ed.lines[sr].data[sc], &ed.lines[sr].data[sc+plen], (ed.lines[sr].len-sc-plen)*sizeof(wchar_t));
                ed.lines[sr].len -= plen;
            } else {
                // Cok satirli paste geri al
                int er = sr + nlcount;
                wchar_t *last_nl = wcsrchr(a->text, L'\n');
                int last_part_len = (int)wcslen(last_nl+1);
                int after_len = ed.lines[er].len - last_part_len;
                wchar_t after[MAKS_SATIR_UZUNLUK];
                if(after_len > 0) memcpy(after, &ed.lines[er].data[last_part_len], after_len*sizeof(wchar_t));
                ed.lines[sr].len = sc;
                satir_kapasite(&ed.lines[sr], sc + after_len);
                if(after_len > 0) { memcpy(&ed.lines[sr].data[sc], after, after_len*sizeof(wchar_t)); ed.lines[sr].len = sc + after_len; }
                for(int r=er; r>sr; r--) satir_sil(r);
            }
            ed.imlec_satir=sr; ed.imlec_sutun=sc; break;
        }
        default: break;
    }
    if(a->text) { free(a->text); a->text = NULL; }
    ed.modified = 1; wcscpy(ed.durum_mesaji, L"Geri alindi!");
}

/* =================================================================
   IMLEC HAREKET FONKSIYONLARI
   yukari/asagi/sola/saga: Tek karakter/satir tasinma
   kelime_sola/saga: Kelime kelime atlama (Ctrl+Yon)
   secim_baslat: Secim modu baslatma (Shift+Yon veya Ctrl+Yon)
   gorunur_yap: Ekrani imlece gore kaydir
   ================================================================= */
// --- Imlec hareketleri ---
void yukari_git(void) { if(ed.imlec_satir>0) { ed.imlec_satir--; if(ed.imlec_sutun>ed.lines[ed.imlec_satir].len) ed.imlec_sutun=ed.lines[ed.imlec_satir].len; } }
void asagi_git(void) { if(ed.imlec_satir<ed.satir_sayisi-1) { ed.imlec_satir++; if(ed.imlec_sutun>ed.lines[ed.imlec_satir].len) ed.imlec_sutun=ed.lines[ed.imlec_satir].len; } }
void sola_git(void) { if(ed.imlec_sutun>0) ed.imlec_sutun--; else if(ed.imlec_satir>0) { ed.imlec_satir--; ed.imlec_sutun=ed.lines[ed.imlec_satir].len; } }
void saga_git(void) { if(ed.imlec_sutun<ed.lines[ed.imlec_satir].len) ed.imlec_sutun++; else if(ed.imlec_satir<ed.satir_sayisi-1) { ed.imlec_satir++; ed.imlec_sutun=0; } }
void kelime_sola(void) {
    if(ed.imlec_sutun==0) { if(ed.imlec_satir>0) { ed.imlec_satir--; ed.imlec_sutun=ed.lines[ed.imlec_satir].len; } return; }
    Satir *l=&ed.lines[ed.imlec_satir]; int c=ed.imlec_sutun-1;
    while(c>0 && l->data[c]==L' ') c--;
    while(c>0 && l->data[c-1]!=L' ') c--;
    ed.imlec_sutun=c;
}
void kelime_saga(void) {
    Satir *l=&ed.lines[ed.imlec_satir];
    if(ed.imlec_sutun>=l->len) { if(ed.imlec_satir<ed.satir_sayisi-1) { ed.imlec_satir++; ed.imlec_sutun=0; } return; }
    int c=ed.imlec_sutun;
    while(c<l->len && l->data[c]!=L' ') c++;
    while(c<l->len && l->data[c]==L' ') c++;
    ed.imlec_sutun=c;
}
void secim_baslat(void) {
    if(!ed.seciliyor) { ed.sec_baslangic_satir=ed.imlec_satir; ed.sec_baslangic_sutun=ed.imlec_sutun; ed.seciliyor=1; }
    ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; ed.secim_var=1;
}
void gorunur_yap(void) {
    konsol_boyutu_al();
    int vis_h = ed.ekran_y - ARAC_Y - DURUM_Y;
    int vis_w = ed.ekran_g - KENAR_G;
    if(ed.imlec_satir < ed.kaydir_satir) ed.kaydir_satir = ed.imlec_satir;
    else if(ed.imlec_satir >= ed.kaydir_satir + vis_h) ed.kaydir_satir = ed.imlec_satir - vis_h + 1;
    if(ed.imlec_sutun < ed.kaydir_sutun) ed.kaydir_sutun = ed.imlec_sutun;
    else if(ed.imlec_sutun >= ed.kaydir_sutun + vis_w) ed.kaydir_sutun = ed.imlec_sutun - vis_w + 1;
}

/* =================================================================
   EKRAN CIZIM FONKSIYONLARI
   arac_cubugu_ciz: Ust kisim - kisayol tuslari
   satir_numaralari_ciz: Sol kenar - numara sutunu
   metin_ciz: Orta alan - duzenlenebilir metin
   durum_ciz: Alt kisim - durum bilgisi
   dy_ciz: Dosya yoneticisi tam ekran gorunumu
   tum_ekran_ciz: Hepsini sirasiyla cizan ana fonksiyon
   ================================================================= */
// --- Ekran cizim ---
void arac_cubugu_ciz(void) {
    const wchar_t *tools[] = {
        L" Dosya Ac(Ctrl+O) ", L" Kaydet(Ctrl+S) ", L" F.Kaydet(Ctrl+W) ",
        L" Ara(Ctrl+F) ", L" Bul/Git(Ctrl+G) ", L" Degistir(Ctrl+R) ",
        L" Kopyala(Ctrl+C) ", L" Kes(Ctrl+X) ", L" Yapistir(Ctrl+V) ",
        L" Geri Al(Ctrl+Z) ", L" Cikis(ESC) ", NULL
    };
    satir_doldur(0, 0, ed.ekran_g, L' ', RNK_ARAC);
    satir_doldur(1, 0, ed.ekran_g, L' ', RNK_ARAC);
    int x = 0, y = 0;
    for(int i = 0; tools[i]; i++) {
        int len = (int)wcslen(tools[i]);
        if(x + len >= ed.ekran_g && y < 1) { y++; x = 0; }
        if(y > 1) break;
        // Parantez icindeki kisayolu farkli renkle yaz
        for(int j = 0; j < len; j++) {
            imlec_ayarla(y, x + j);
            if(tools[i][j] == L'(') {
                renk_ayarla(RNK_ARAC_KISAYOL);
                while(j < len && tools[i][j] != L')') { wchar_t c[2]={tools[i][j],0}; DWORD w; WriteConsoleW(ed.hOut,c,1,&w,NULL); j++; }
                if(j<len) { wchar_t c[2]={L')',0}; DWORD w; WriteConsoleW(ed.hOut,c,1,&w,NULL); }
                renk_ayarla(RNK_ARAC);
            } else {
                renk_ayarla(RNK_ARAC);
                wchar_t c[2]={tools[i][j],0}; DWORD w; WriteConsoleW(ed.hOut,c,1,&w,NULL);
            }
        }
        x += len;
    }
    satir_doldur(2, 0, ed.ekran_g, L'-', RNK_AYIRICI);
}
void satir_numaralari_ciz(void) {
    int vis_h = ed.ekran_y - ARAC_Y - DURUM_Y;
    for(int i = 0; i < vis_h; i++) {
        int li = ed.kaydir_satir + i;
        int y = ARAC_Y + i;
        if(y >= ed.ekran_y - DURUM_Y) break;
        wchar_t num[16];
        if(li < ed.satir_sayisi) swprintf(num, 15, L"%5d ", li+1);
        else swprintf(num, 15, L"      ");
        imlec_ayarla(y, 0); renk_ayarla(RNK_SATIR_NO);
        DWORD w; WriteConsoleW(ed.hOut, num, KENAR_G, &w, NULL);
    }
}
void metin_ciz(void) {
    int vis_h = ed.ekran_y - ARAC_Y - DURUM_Y;
    int vis_w = ed.ekran_g - KENAR_G;
    for(int i = 0; i < vis_h; i++) {
        int li = ed.kaydir_satir + i;
        int y = ARAC_Y + i;
        if(y >= ed.ekran_y - DURUM_Y) break;
        imlec_ayarla(y, KENAR_G);
        if(li < ed.satir_sayisi) {
            Satir *l = &ed.lines[li];
            for(int j = 0; j < vis_w; j++) {
                int ci = ed.kaydir_sutun + j;
                wchar_t ch = (ci < l->len) ? l->data[ci] : L' ';
                WORD attr = RNK_METIN;
                if(secimde_mi(li, ci)) attr = RNK_SECIM;
                else if(ed.arama_aktif) {
                    int mi = arama_eslesmesi_mi(li, ci);
                    if(mi >= 0) attr = (mi == ed.arama_indeks) ? RNK_AKTIF_ESLESME : RNK_ARAMA;
                }
                renk_ayarla(attr);
                wchar_t buf[2] = {ch, 0}; DWORD w; WriteConsoleW(ed.hOut, buf, 1, &w, NULL);
            }
        } else {
            satir_doldur(y, KENAR_G, vis_w, L' ', RNK_METIN);
        }
    }
}
void durum_ciz(void) {
    int y = ed.ekran_y - 1;
    satir_doldur(y, 0, ed.ekran_g, L' ', RNK_DURUM);
    wchar_t status[512];
    const wchar_t *fn = ed.dosya_adi[0] ? ed.dosya_adi : L"[Yeni Dosya]";
    const wchar_t *mod = ed.modified ? L" *" : L"";
    wchar_t mode_str[256] = L"";
    if(ed.mode == 1) swprintf(mode_str, 255, L" | ARA: %s", ed.girdi_tampon);
    else if(ed.mode == 2) swprintf(mode_str, 255, L" | BUL (%d/%d) <-/-> gezin", ed.arama_indeks+1, ed.arama_sayisi);
    else if(ed.mode == 3) {
        if(ed.degistir_adim==0) swprintf(mode_str, 255, L" | DEGISTIR-Bul: %s", ed.girdi_tampon);
        else swprintf(mode_str, 255, L" | DEGISTIR-Yeni: %s", ed.girdi_tampon);
    }
    swprintf(status, 511, L" %s%s | Satir:%d/%d Sutun:%d%s", fn, mod, ed.imlec_satir+1, ed.satir_sayisi, ed.imlec_sutun+1, mode_str);
    if(ed.durum_mesaji[0]) { wcscat(status, L" | "); wcscat(status, ed.durum_mesaji); }
    int sl = (int)wcslen(status); if(sl > ed.ekran_g-1) sl = ed.ekran_g-1;
    konumda_yaz(y, 0, status, RNK_DURUM);
}

/* =================================================================
   DOSYA YONETICISI
   Klasor icerigini listeler, dosya secmeye ve dizinler arasi
   gezinmeye olanak tanir. Kaydetme modunda dosya adi girilir.
   ================================================================= */
// --- Dosya yoneticisi ---
void dy_liste_guncelle(void) {
    ed.dy_oge_sayisi = 0;
    wchar_t pattern[MAKS_YOL_UZUNLUK];
    swprintf(pattern, MAKS_YOL_UZUNLUK-1, L"%s\\*", ed.dy_yol);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if(h == INVALID_HANDLE_VALUE) return;
    // Once klasorler
    do {
        if(wcscmp(fd.cFileName, L".") == 0) continue;
        if(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if(ed.dy_oge_sayisi < MAKS_DY_OGE) {
                wcscpy(ed.dy_ogeler[ed.dy_oge_sayisi], fd.cFileName);
                ed.dy_klasor_mu[ed.dy_oge_sayisi] = 1;
                ed.dy_oge_sayisi++;
            }
        }
    } while(FindNextFileW(h, &fd));
    FindClose(h);
    // Sonra dosyalar
    h = FindFirstFileW(pattern, &fd);
    if(h == INVALID_HANDLE_VALUE) return;
    do {
        if(wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if(!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            if(ed.dy_oge_sayisi < MAKS_DY_OGE) {
                wcscpy(ed.dy_ogeler[ed.dy_oge_sayisi], fd.cFileName);
                ed.dy_klasor_mu[ed.dy_oge_sayisi] = 0;
                ed.dy_oge_sayisi++;
            }
        }
    } while(FindNextFileW(h, &fd));
    FindClose(h);
}
void dy_ciz(void) {
    ekrani_temizle();
    wchar_t title[512]; swprintf(title, 511, L" Dosya Yoneticisi - %s", ed.dy_yol);
    satir_doldur(0,0,ed.ekran_g,L' ',RNK_DY_BASLIK); konumda_yaz(0,0,title,RNK_DY_BASLIK);
    satir_doldur(1,0,ed.ekran_g,L' ',RNK_ARAC); konumda_yaz(1,0,L" Up/Down:Sec  Enter:Ac/Gir  Backspace:Ust Dizin  ESC:Iptal",RNK_ARAC);
    satir_doldur(2,0,ed.ekran_g,L'-',RNK_AYIRICI);
    dy_liste_guncelle();
    int vis = ed.ekran_y - 5;
    int scroll = 0;
    if(ed.dy_indeks >= vis) scroll = ed.dy_indeks - vis + 1;
    for(int i = 0; i < vis; i++) {
        int idx = scroll + i; int y = 3 + i;
        if(y >= ed.ekran_y - 1) break;
        satir_doldur(y, 0, ed.ekran_g, L' ', RNK_METIN);
        if(idx < ed.dy_oge_sayisi) {
            wchar_t disp[512];
            if(ed.dy_klasor_mu[idx]) swprintf(disp, 511, L"  [DIR] %s", ed.dy_ogeler[idx]);
            else swprintf(disp, 511, L"  [FIL] %s", ed.dy_ogeler[idx]);
            WORD attr = (idx == ed.dy_indeks) ? RNK_DY_SECIM : RNK_METIN;
            konumda_yaz(y, 0, disp, attr);
        }
    }
    int by = ed.ekran_y - 1;
    satir_doldur(by,0,ed.ekran_g,L' ',RNK_DURUM);
    if(ed.mode == 5) { // save
        wchar_t inp[300]; swprintf(inp, 299, L" Dosya adi: %s_", ed.dy_girdi);
        konumda_yaz(by, 0, inp, RNK_DURUM);
    } else {
        konumda_yaz(by, 0, L" Bir dosya secin ve Enter'a basin", RNK_DURUM);
    }
}

void tum_ekran_ciz(void) {
    if(ed.mode == 4 || ed.mode == 5) { dy_ciz(); return; }
    konsol_boyutu_al();
    arac_cubugu_ciz();
    satir_numaralari_ciz();
    metin_ciz();
    durum_ciz();
    // Imlec konumu
    int cy = ARAC_Y + (ed.imlec_satir - ed.kaydir_satir);
    int cx = KENAR_G + (ed.imlec_sutun - ed.kaydir_sutun);
    if(cy >= ARAC_Y && cy < ed.ekran_y - DURUM_Y && cx >= KENAR_G && cx < ed.ekran_g)
        imlec_ayarla(cy, cx);
}

/* =================================================================
   CIKIS ONAYI
   Kaydedilmemis degisiklik varken kullaniciya sorar:
   E/Y = Kaydet ve cik, H/N = Kaydetmeden cik, I = Iptal
   ================================================================= */
// --- Cikis onay ---
void cikis_onayla(void) {
    int y = ed.ekran_y / 2;
    const wchar_t *msg = L" Dosya kaydedilmedi! Kaydetmek istiyor musunuz? (E/H/I) ";
    konumda_yaz(y, (ed.ekran_g-(int)wcslen(msg))/2, msg, RNK_DY_SECIM);
    while(1) {
        if(_kbhit()) {
            wchar_t ch = _getwch();
            if(ch==L'e'||ch==L'E'||ch==L'y'||ch==L'Y') {
                if(ed.dosya_adi[0]) { dosya_kaydet(ed.dosya_adi); ed.running=0; }
                else { ed.mode=5; ed.dy_girdi[0]=0; ed.dy_girdi_uzunluk=0; ed.dy_indeks=0; }
                return;
            }
            if(ch==L'h'||ch==L'H'||ch==L'n'||ch==L'N') { ed.running=0; return; }
            if(ch==L'i'||ch==L'I'||ch==27) return;
        }
        Sleep(30);
    }
}

/* =================================================================
   TUS ISLEME FONKSIYONLARI
   Her editor modu icin ayri tus isleme fonksiyonu vardir.
   dy_tus_isle: Dosya yoneticisi modunda
   arama_tus_isle: Arama modunda
   gezinme_tus_isle: Arama gezinme modunda
   degistirme_tus_isle: Bul-Degistir modunda
   duzenleme_tus_isle: Normal duzenleme modunda (ana mod)
   ================================================================= */
// --- Tus islemleri ---
void dy_tus_isle(void) {
    wchar_t ch = _getwch();
    if(ch == 27) { ed.mode = 0; ekrani_temizle(); return; }
    if(ch == 0 || ch == 0xE0) {
        ch = _getwch();
        if(ch == 72 && ed.dy_indeks > 0) ed.dy_indeks--; // UP
        if(ch == 80 && ed.dy_indeks < ed.dy_oge_sayisi-1) ed.dy_indeks++; // DOWN
        return;
    }
    if(ch == 8) { // Backspace
        if(ed.mode == 5 && ed.dy_girdi_uzunluk > 0) { ed.dy_girdi[--ed.dy_girdi_uzunluk] = 0; return; }
        // Ust dizine git
        wchar_t *last = wcsrchr(ed.dy_yol, L'\\');
        if(last && last != ed.dy_yol) { *last = 0; ed.dy_indeks = 0; }
        return;
    }
    if(ch == 13) { // Enter
        if(ed.mode == 5 && ed.dy_girdi_uzunluk > 0) {
            wchar_t fp[MAKS_YOL_UZUNLUK]; swprintf(fp, MAKS_YOL_UZUNLUK-1, L"%s\\%s", ed.dy_yol, ed.dy_girdi);
            dosya_kaydet(fp); ed.mode = 0; ekrani_temizle(); return;
        }
        if(ed.dy_oge_sayisi > 0) {
            wchar_t fp[MAKS_YOL_UZUNLUK]; swprintf(fp, MAKS_YOL_UZUNLUK-1, L"%s\\%s", ed.dy_yol, ed.dy_ogeler[ed.dy_indeks]);
            if(ed.dy_klasor_mu[ed.dy_indeks]) { wcscpy(ed.dy_yol, fp); ed.dy_indeks = 0; }
            else if(ed.mode == 4) { dosya_ac(fp); ed.mode = 0; ekrani_temizle(); }
        }
        return;
    }
    if(ed.mode == 5 && ch >= 32 && ed.dy_girdi_uzunluk < 254) {
        ed.dy_girdi[ed.dy_girdi_uzunluk++] = ch; ed.dy_girdi[ed.dy_girdi_uzunluk] = 0;
    }
}
void arama_tus_isle(void) {
    wchar_t ch = _getwch();
    if(ch == 27) { ed.mode=0; ed.arama_aktif=0; ed.arama_sayisi=0; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; return; }
    if(ch == 0 || ch == 0xE0) { _getwch(); return; }
    if(ch == 13) {
        wcscpy(ed.arama_terimi, ed.girdi_tampon);
        tumunu_bul(ed.arama_terimi);
        if(ed.arama_sayisi > 0) { ed.arama_aktif=1; ed.arama_indeks=0; eslesmeye_git(0); swprintf(ed.durum_mesaji,255,L"%d eslesme bulundu!",ed.arama_sayisi); }
        else { wcscpy(ed.durum_mesaji, L"Eslesme bulunamadi!"); ed.arama_aktif=0; }
        ed.mode=0; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; return;
    }
    if(ch == 8 && ed.girdi_uzunluk > 0) { ed.girdi_tampon[--ed.girdi_uzunluk] = 0; return; }
    if(ch >= 32 && ed.girdi_uzunluk < 254) { ed.girdi_tampon[ed.girdi_uzunluk++] = ch; ed.girdi_tampon[ed.girdi_uzunluk] = 0; }
}
void gezinme_tus_isle(void) {
    wchar_t ch = _getwch();
    if(ch == 27) { ed.mode=0; ed.arama_aktif=0; ed.arama_sayisi=0; return; }
    if(ch == 0 || ch == 0xE0) {
        ch = _getwch();
        if(ch == 77) { eslesmeye_git(ed.arama_indeks+1); } // RIGHT
        if(ch == 75) { eslesmeye_git(ed.arama_indeks-1); } // LEFT
        return;
    }
    if(ch == 13) eslesmeye_git(ed.arama_indeks+1);
}
void degistirme_tus_isle(void) {
    wchar_t ch = _getwch();
    if(ch == 27) { ed.mode=0; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; ed.degistir_adim=0; wcscpy(ed.durum_mesaji,L"Iptal edildi."); return; }
    if(ch == 0 || ch == 0xE0) { _getwch(); return; }
    if(ch == 13) {
        if(ed.degistir_adim == 0) { wcscpy(ed.degistir_bul, ed.girdi_tampon); ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; ed.degistir_adim=1; }
        else { wcscpy(ed.degistir_yeni, ed.girdi_tampon); tumunu_degistir(ed.degistir_bul, ed.degistir_yeni); ed.mode=0; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; ed.degistir_adim=0; }
        return;
    }
    if(ch == 8 && ed.girdi_uzunluk > 0) { ed.girdi_tampon[--ed.girdi_uzunluk] = 0; return; }
    if(ch >= 32 && ed.girdi_uzunluk < 254) { ed.girdi_tampon[ed.girdi_uzunluk++] = ch; ed.girdi_tampon[ed.girdi_uzunluk] = 0; }
}
void duzenleme_tus_isle(void) {
    wchar_t ch = _getwch();
    // ESC
    if(ch == 27) {
        if(ed.arama_aktif) { ed.arama_aktif=0; ed.arama_sayisi=0; return; }
        if(ed.modified) cikis_onayla(); else ed.running=0;
        return;
    }
    // Ctrl+O
    if(ch == 15) { ed.mode=4; ed.dy_indeks=0; ekrani_temizle(); return; }
    // Ctrl+S
    if(ch == 19) { if(ed.dosya_adi[0]) dosya_kaydet(ed.dosya_adi); else { ed.mode=5; ed.dy_girdi[0]=0; ed.dy_girdi_uzunluk=0; ed.dy_indeks=0; ekrani_temizle(); } return; }
    // Ctrl+W (Farkli Kaydet)
    if(ch == 23) { ed.mode=5; ed.dy_girdi[0]=0; ed.dy_girdi_uzunluk=0; ed.dy_indeks=0; ekrani_temizle(); return; }
    // Ctrl+F
    if(ch == 6) { ed.mode=1; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; return; }
    // Ctrl+G
    if(ch == 7) { if(ed.arama_sayisi>0) ed.mode=2; else { ed.mode=1; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; } return; }
    // Ctrl+R (Degistir)
    if(ch == 18) { ed.mode=3; ed.girdi_uzunluk=0; ed.girdi_tampon[0]=0; ed.degistir_adim=0; return; }
    // Ctrl+C
    if(ch == 3) { secimi_kopyala(); return; }
    // Ctrl+X
    if(ch == 24) { secimi_kes(); return; }
    // Ctrl+V
    if(ch == 22) { metin_yapistir(); return; }
    // Ctrl+Z
    if(ch == 26) { undo(); return; }
    // Ctrl+Backspace
    if(ch == 127) { secimi_temizle(); ed_kelime_sil(); return; }
    // Backspace
    if(ch == 8) { if(secim_var_mi()) secimi_sil(); else ed_geri_sil(); return; }
    // Enter
    if(ch == 13) { if(secim_var_mi()) secimi_sil(); ed_yeni_satir(); return; }
    // Tab
    if(ch == 9) { for(int i=0;i<4;i++) ed_karakter_ekle(L' '); return; }
    // Ozel tuslar
    if(ch == 0 || ch == 0xE0) {
        (void)ch;
        ch = _getwch();
        // Ctrl+Backspace (bazi terminaller)
        if(ch == 14) { secimi_temizle(); ed_kelime_sil(); return; }
        // Normal yon tuslari
        if(ch == 72) { secimi_temizle(); yukari_git(); return; } // UP
        if(ch == 80) { secimi_temizle(); asagi_git(); return; } // DOWN
        if(ch == 75) { secimi_temizle(); sola_git(); return; } // LEFT
        if(ch == 77) { secimi_temizle(); saga_git(); return; } // RIGHT
        if(ch == 71) { secimi_temizle(); ed.imlec_sutun=0; return; } // HOME
        if(ch == 79) { secimi_temizle(); ed.imlec_sutun=ed.lines[ed.imlec_satir].len; return; } // END
        if(ch == 73) { int pg=ed.ekran_y-ARAC_Y-DURUM_Y; ed.imlec_satir-=pg; if(ed.imlec_satir<0)ed.imlec_satir=0; if(ed.imlec_sutun>ed.lines[ed.imlec_satir].len) ed.imlec_sutun=ed.lines[ed.imlec_satir].len; return; } // PGUP
        if(ch == 81) { int pg=ed.ekran_y-ARAC_Y-DURUM_Y; ed.imlec_satir+=pg; if(ed.imlec_satir>=ed.satir_sayisi)ed.imlec_satir=ed.satir_sayisi-1; if(ed.imlec_sutun>ed.lines[ed.imlec_satir].len) ed.imlec_sutun=ed.lines[ed.imlec_satir].len; return; } // PGDN
        if(ch == 83) { // DELETE
            if(secim_var_mi()) secimi_sil();
            else if(ed.imlec_sutun < ed.lines[ed.imlec_satir].len) { geri_alma_ekle(GA_KARAKTER_SIL, ed.imlec_satir, ed.imlec_sutun, ed.lines[ed.imlec_satir].data[ed.imlec_sutun]); satir_karakter_sil(&ed.lines[ed.imlec_satir], ed.imlec_sutun); ed.modified=1; }
            else if(ed.imlec_satir < ed.satir_sayisi-1) { satir_birlesik(&ed.lines[ed.imlec_satir], &ed.lines[ed.imlec_satir+1]); satir_sil(ed.imlec_satir+1); geri_alma_ekle(GA_SATIR_SIL, ed.imlec_satir, ed.imlec_sutun, 0); ed.modified=1; }
            return;
        }
        // Ctrl+Yon (secim)
        if(ch == 115) { secim_baslat(); sola_git(); ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; return; } // Ctrl+Left
        if(ch == 116) { secim_baslat(); saga_git(); ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; return; } // Ctrl+Right
        if(ch == 141) { secim_baslat(); yukari_git(); ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; return; } // Ctrl+Up
        if(ch == 145) { secim_baslat(); asagi_git(); ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; return; } // Ctrl+Down
        // Ctrl+Shift+Yon (kelime bazli secim)
        if(ch == 136) { secim_baslat(); kelime_sola(); ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; return; }
        if(ch == 137) { secim_baslat(); kelime_saga(); ed.sec_bitis_satir=ed.imlec_satir; ed.sec_bitis_sutun=ed.imlec_sutun; return; }
        return;
    }
    // Normal karakter
    if(ch >= 32) { if(secim_var_mi()) secimi_sil(); ed_karakter_ekle(ch); }
}

/* =================================================================
   ANA PROGRAM DONGUSU
   1. Konsolu hazirla ve editoru baslat
   2. Komut satiri argumani varsa dosyayi ac
   3. Sonsuz dongu: ciz -> tus oku -> isle
   4. ESC ile cikisda ekrani temizle
   ================================================================= */
// --- Ana dongu ---
int main(int _argc, char *_argv[]) {
    int argc;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    editor_baslat();
    if(argc > 1) { if(GetFileAttributesW(argv[1]) != INVALID_FILE_ATTRIBUTES) dosya_ac(argv[1]); }
    ekrani_temizle();
    CONSOLE_CURSOR_INFO ci = {25, TRUE};
    SetConsoleCursorInfo(ed.hOut, &ci);
    while(ed.running) {
        gorunur_yap();
        tum_ekran_ciz();
        ed.durum_mesaji[0] = 0;
        if(ed.mode == 0) duzenleme_tus_isle();
        else if(ed.mode == 1) arama_tus_isle();
        else if(ed.mode == 2) gezinme_tus_isle();
        else if(ed.mode == 3) degistirme_tus_isle();
        else dy_tus_isle();
    }
    ekrani_temizle(); renk_ayarla(RNK_METIN);
    if(argv) LocalFree(argv);
    return 0;
}
