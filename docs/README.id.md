# ARW Preview Tools

[English](../README.md) · [Unduh untuk Windows x64](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [Rilis terbaru dan nilai SHA-256](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest)

Lihat gambar mini foto ARW dari kamera Sony di File Explorer. Klik dua kali foto untuk memperbesar detailnya di Microsoft Photos. Aplikasi ini membaca JPEG yang disisipkan kamera ke dalam berkas ARW. Data RAW tidak diolah dan berkas ARW asli tetap utuh.

**Persyaratan sistem**　Windows 11 x64 dan Microsoft Photos. Pengujian dengan Sony α7R VI (ILCE-7RM6) berhasil menampilkan foto hingga 9.984 × 6.656 piksel. Resolusi bergantung pada pengaturan kamera. Dukungan untuk model Sony lainnya bergantung pada format JPEG yang disisipkan.

## Pemasangan

1. Unduh `ARW-Preview-Setup-x64.exe`. Berkas pemasangan ini belum ditandatangani secara digital. Buka PowerShell di folder unduhan, jalankan perintah berikut, lalu cocokkan nilai SHA-256 dengan yang tercantum di halaman rilis.

   ```powershell
   Get-FileHash -LiteralPath .\ARW-Preview-Setup-x64.exe -Algorithm SHA256
   ```

2. Jalankan berkas pemasangan. Aplikasi hanya dipasang untuk akun Windows yang sedang digunakan.
3. Buka **Pengaturan → Aplikasi → Aplikasi default**, cari `.arw`, lalu pilih **ARW High Resolution Preview**. Kini saat Anda mengeklik dua kali berkas ARW, foto beresolusi tinggi akan terbuka di Photos.

## Melihat foto

| Tindakan | Cara |
| --- | --- |
| Menampilkan gambar mini | Di File Explorer, pilih **Tampilan → Ikon besar**. |
| Membuka panel pratinjau di sebelah kanan | Pilih foto, lalu tekan `Alt + P`. |
| Memperbesar foto | Klik dua kali berkas ARW dan putar roda tetikus di Photos. |
| Beralih ke foto sebelumnya atau berikutnya | Tekan `←` atau `→`, atau arahkan penunjuk ke tepi kiri atau kanan foto dan klik panah yang muncul. |

Aplikasi memuat lebih awal hingga 22 foto sebelum dan 22 foto sesudah foto yang sedang dilihat dalam folder yang sama. Biarkan kartu memori terhubung selama melihat foto. Jika Anda berpindah dengan cepat, foto berikutnya mungkin baru muncul setelah beberapa detik.

Setiap jendela dapat menggunakan ruang penyimpanan lokal hingga beberapa ratus MB untuk sementara. Saat jendela ditutup, salinan JPEG sementara yang belum diubah akan dihapus. **Untuk menyimpan hasil suntingan, simpan salinan di folder lain.**

## Menghapus instalasi

Kembalikan aplikasi default untuk `.arw` ke **Photos**. Tutup jendela Photos yang dibuka dari berkas ARW dan panel pratinjau File Explorer. Buka **Pengaturan → Aplikasi → Aplikasi terinstal**, lalu hapus instalasi **ARW Preview Tools**.

[0BSD](../LICENSE)
