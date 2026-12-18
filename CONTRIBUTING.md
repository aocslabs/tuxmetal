# Berkontribusi

Laporan uji dari Xiaomi Pad 7 (`uke`) paling membantu saat ini.

## Melapor

- Pakai template [Laporan masalah atau Hasil uji hardware](https://github.com/aocslabs/xiaomi-pad7-dualboot/issues/new/choose).
- Hapus nomor seri, alamat MAC, nama Wi-Fi, dan kunci dari log.
- Jangan mengunggah ROM, firmware, isi `persist`, atau cadangan partisi.

## Mengubah kode

1. Buat branch dari `main`, lalu buka pull request.
2. CI harus hijau: ShellCheck, uji mandiri menu boot, dan pemeriksaan Python.
3. Tulis di pull request apakah perubahan sudah dicoba di tablet atau hanya di PC.

Menguji menu boot di PC (Fedora):

```sh
HW=/path/ke/uke-linux-hardware-support/components/uke-boot/src bash bootmenu/build.sh
```

## Aturan keselamatan

- Skrip yang menulis ke tablet harus memeriksa model, membaca ulang hasilnya, dan bisa membatalkan.
- Tidak ada skrip yang mengunci bootloader, menulis XBL/ABL, atau menulis `persist`.
- Kernel Linux tidak boleh ditulis ke `boot_a`, karena itu milik Android.

## Tracker

Setiap langkah menuju MVP punya issue. Menutup issue mencentang langkahnya di [PROGRES](docs/PROGRES.md), dan mencentang di sana menutup issue-nya.
