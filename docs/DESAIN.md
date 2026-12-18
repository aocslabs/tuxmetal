# Desain

## Tata letak penyimpanan (UFS LUN 0, blok 4096 byte)

| Bagian | Isi | Ukuran |
|---|---|---|
| 1–30 | Partisi Xiaomi, tidak diubah | – |
| 31 `super` | Sistem Android | 10,5 GiB |
| 32 `userdata` | Data Android, blok 2961408–18165759 | 58,0 GiB |
| 33 `linux` | Root Linux (ext4), blok 18165760–30709754 | 47,9 GiB |

Tabel asli punya tepat 32 entri dan semuanya terpakai, jadi `gpt_split.py` memperluasnya menjadi 64 di ruang yang memang sudah dicadangkan. Bootloader bawaan menerimanya.

| | Slot A | Slot B |
|---|---|---|
| `boot` | Kernel Android | Kernel Linux, initramfs tertanam |
| `init_boot` | Dipatch Magisk | Bawaan |
| `dtbo`, `vendor_boot`, `vbmeta`, firmware | Bawaan | Bawaan |

## Alur menyala

```mermaid
flowchart TD
  P[Tombol power] --> X[Bootloader, slot B aktif]
  X --> K[Kernel Linux]
  K --> M{Menu pilihan}
  M -- Linux --> L[Layar login, lalu Hyprland]
  M -- Android --> S[uke-slot a, restart]
  S --> A[Android di slot A]
  A --> R[Modul Magisk mengaktifkan slot B]
  R -. power on berikutnya .-> P
```

Memilih Android butuh satu restart tambahan. Menu ini berjalan di atas kernel Linux, bukan sebelum OS seperti rEFInd asli. Kalau Linux rusak, menu ikut hilang dan Android dipilih lewat `fastboot set_active a`.

## Menu boot

- Pilihan: Linux, Android, Matikan. Hitung mundur 10 detik ke pilihan terakhir.
- Volume memindah pilihan, power memilih, sentuhan juga bisa.
- Kalau menu gagal tampil, boot lanjut ke Linux.
- `UKE_MENU_ROTATE` mengatur arah layar bila terbalik.

## Desain antarmuka

| Elemen | Nilai |
|---|---|
| Latar | `#141a22`, tembus 90% |
| Ubin | `#263241`, aktif `#3a5f7d`, sudut 12–20 px |
| Aksen / teks | `#7fc8ff` / `#eef3f8` |
| Target sentuh | Minimal 44 px |
| Skala layar | 2 (`SCALE` di `hypr/hyprland.lua`, `UKE_SCALE` untuk rotasi) |

Blur dan bayangan dimatikan untuk menghemat baterai. Keyboard layar mengirim ketikan lewat `wtype`, satu proses per ketukan; ganti dengan klien tetap kalau terasa lambat.

Hyprland 0.57 memakai konfigurasi **Lua**, jadi contoh `hyprland.conf` lama tidak berlaku.

## Keputusan penting

| Keputusan | Alasan |
|---|---|
| Fedora, bukan CachyOS | Repo CachyOS hanya x86_64, tablet ini ARM64 |
| `boot_b` memakai footer AVB | `vbmeta` resmi merantai `boot`; tanpa footer tablet kembali ke fastboot |
| Partisi lewat Android yang di-root | Skrip ROM resmi melewati GPT dan OrangeFox menolak mengubah partisi |
| Layanan `uke-userdata-*` dimatikan | Updater kernel bawaan menulis ke slot tidak aktif, yaitu slot Android |
| Pembaruan Android dimatikan | OTA menulis ke slot tidak aktif, yaitu slot Linux |
| KDE tetap terpasang | Sesi cadangan bila Hyprland bermasalah |
