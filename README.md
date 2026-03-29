# Mini Notepad++ (Konsol Tabanlı Metin Editörü)

Windows Console API kullanılarak C dili ile geliştirilmiş, harici GUI (Grafiksel Kullanıcı Arayüzü) kütüphanesi gerektirmeyen, hafif ve yetenekli bir konsol metin editörüdür. 

*Kocaeli Üniversitesi - Bilgisayar Mühendisliği / Programlama Laboratuvarı-II - Proje 1 kapsamında geliştirilmiştir.*

## Özellikler

Bu editör, standart bir konsol uygulamasından beklenenden çok daha fazla metin düzenleme yeteneğine sahiptir:

* **Zengin Konsol Arayüzü:** Araç çubuğu, durum çubuğu, satır numaraları ve aktif seçimleri vurgulayan renkli konsol tasarımı.
* **Dinamik Bellek Yönetimi:** Satır kapasiteleri doldukça otomatik genişler (`realloc` ile), böylece uzun metinlerde çökme yaşanmaz.
* **Gelişmiş Düzenleme ve Pano:** * Karakter bazlı veya kelime bazlı (Ctrl + Yön tuşları) gezinme.
    * Metin seçme, Kopyala, Kes ve Yapıştır (Windows işletim sistemi panosu ile tam entegre).
* **Geri Alma (Undo) Sistemi:** Yapılan son 5.000 işlemi (karakter ekleme/silme, satır bölme, toplu değiştirme, yapıştırma vb.) geri alabilme.
* **Arama ve Değiştirme:** Tüm metin içinde kelime arama, eşleşmeler arasında gezinme ve toplu metin değiştirme (Replace All).
* **Dahili Dosya Yöneticisi:** Konsol içinden dizinler arasında gezinme, klasörleri listeleme ve dosya açma/kaydetme arayüzü.
* **UTF-8 Desteği:** Dosyaları UTF-8 formatında okuma ve yazma.
* **Güvenli Çıkış:** Kaydedilmemiş değişiklikler var ise çıkışta kullanıcıyı uyararak veri kaybını önler.

## Gereksinimler

* **İşletim Sistemi:** Windows (Windows Console API kullanıldığı için Unix/Linux sistemlerle uyumlu değildir).
* **Derleyici:** MinGW (GCC) veya herhangi bir standart C derleyicisi.

## Derleme ve Çalıştırma

Terminal veya Komut İstemcisi (CMD) üzerinden projeyi derlemek ve çalıştırmak için aşağıdaki adımları izleyin:

**Derlemek için:**
```bash
gcc main.c -o main.exe
