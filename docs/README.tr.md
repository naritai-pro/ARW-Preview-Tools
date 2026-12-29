# ARW Preview Tools

Türkçe · [English](../README.md) · [0BSD](../LICENSE)

Sony ARW dosyalarının küçük resimlerini ve önizlemelerini Dosya Gezgini’nde görün. Bir fotoğrafa çift tıklayarak onu **Microsoft Fotoğraflar** uygulamasında yüksek çözünürlükte açın.

**Gereksinimler** · Windows 11 x64 ve Microsoft Fotoğraflar. Araçlar Sony α7R VI (ILCE-7RM6) ile test edilmiştir. Diğer Sony modellerinde destek, ARW dosyasının biçimine bağlıdır. Program, dosyaya gömülü JPEG görüntüleri arasından çözünürlüğü en yüksek olanı çıkarır. Bu modelde çözünürlük 9984 × 6656 piksele kadar çıkar. RAW verileri işlenmez.

## Kurulum

1. [Kurulum dosyasını indirin](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). EXE dosyası dijital olarak imzalanmamıştır. Çalıştırmadan önce dosyanın SHA-256 özetini [son sürümün sayfasında](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest) yayımlanan değerle karşılaştırın.
2. `ARW-Preview-Setup-x64.exe` dosyasını çalıştırın ve araçları kendi Windows hesabınız için yükleyin.
3. **Ayarlar → Uygulamalar → Varsayılan uygulamalar** bölümünde `.arw` uzantısını arayın ve **ARW High Resolution Preview** seçeneğini belirleyin.

## Fotoğraflara göz atma

- Dosya Gezgini’nde **Görünüm → Büyük simgeler** seçeneğini belirleyin. Önizleme bölmesini açmak veya kapatmak için `Alt` + `P` tuşlarına basın.
- Bir ARW dosyasına çift tıklayın. Aynı klasördeki fotoğraflar arasında geçiş yapmak için `←` / `→` tuşlarını veya görüntünün iki yanındaki okları kullanın. Fare tekerleğiyle yakınlaştırıp uzaklaştırabilirsiniz.

Program, görüntülediğiniz fotoğraftan önceki ve sonraki 22’şer fotoğrafı yerel diskte geçici olarak hazırlar. Açık her pencere birkaç yüz MB disk alanı kullanabilir. Hızlı geçişlerde fotoğrafların yüklenmesi birkaç saniye sürebilir.

Fotoğraflar uygulaması geçici bir JPEG kopyası gösterir. Özgün ARW dosyası değişmez. Düzenlemelerinizi saklamak için başka bir klasöre kaydedin. Pencereyi kapattığınızda değişiklik yapılmamış geçici kopyalar silinir.

## Kaldırma

Önce `.arw` uzantısı için **Microsoft Fotoğraflar** uygulamasını yeniden varsayılan olarak ayarlayın. ARW dosyalarından açtığınız Fotoğraflar pencerelerini ve Dosya Gezgini’nin önizleme bölmesini kapatın. **Ayarlar → Uygulamalar → Yüklü uygulamalar** bölümünden **ARW Preview Tools** uygulamasını kaldırın.
