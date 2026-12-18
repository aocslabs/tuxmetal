# Dual boot Android + Linux di Xiaomi Pad 7 (`uke`)

Android di slot A, Fedora dengan **Hyprland + Quickshell** di slot B, dan menu pilihan mirip rEFInd saat tablet dinyalakan.

> **Status: MVP belum pernah dinyalakan di tablet.** Root, cadangan, partisi, dan ROM sudah dikerjakan di tablet asli. Image Linux sudah dibuat di PC, tetapi belum di-flash. Lihat [PROGRES](docs/PROGRES.md).

![Menu boot](docs/img/bootmenu.png)
![Panel dan keyboard layar](docs/img/panel-keyboard.png)

*Gambar menu dihasilkan mode `--preview`. Panel Quickshell diambil dari compositor uji di PC, bukan dari tablet.*

## Mulai dari mana

| Ingin apa | Buka |
|---|---|
| Melanjutkan pekerjaan | [docs/PROGRES.md](docs/PROGRES.md) |
| Tablet bermasalah | [docs/PEMULIHAN.md](docs/PEMULIHAN.md) |
| Memahami cara kerjanya | [docs/DESAIN.md](docs/DESAIN.md) |
| Driver, kernel, dan status hardware | [docs/PETA-KERNEL.md](docs/PETA-KERNEL.md) |

## Isi repo

| Folder | Isi |
|---|---|
| `bootmenu/` | Menu Android/Linux (DRM + cairo + evdev) dan `uke-slot` untuk pindah slot |
| `android-module/` | Modul Magisk yang mengaktifkan lagi slot B setelah Android menyala |
| `hypr/`, `quickshell/` | Konfigurasi sentuh: bar, pengaturan cepat, peluncur, keyboard layar, rotasi, tombol power |
| `devlink/` | Jalur USB sementara (serial + SSH) untuk penyiapan. **Wajib dilepas setelah selesai** |
| `scripts/` | Build, root, cadangan, partisi, pembuatan image |
| `sources.lock` | Commit persis dari proyek uke-linux yang dipakai |

## Perangkat yang dipakai

Xiaomi Pad 7 `2410CRP4CG`, Snapdragon 7+ Gen 3 (SM7675), RAM 8 GB, 128 GB (UFS SK hynix), HyperOS `OS3.0.304.0.WOZIDXM` (Android 16), bootloader terbuka. Jangan pakai untuk model, ROM, atau kapasitas lain tanpa memeriksa ulang setiap langkah.

## Yang sengaja tidak ada di sini

| Berkas | Cara mendapatkannya |
|---|---|
| ROM fastboot resmi (7,2 GB) | `uke_id_global_images_OS3.0.304.0.WOZIDXM…tgz` dari `cdnorg.d.miui.com`, MD5 `47f7a3cc332f80e77e25d735795764e5` |
| Image Linux | Buat ulang dengan `scripts/` (memuat firmware Xiaomi, jadi tidak dibagikan) |
| Magisk 31.1 | [Rilis resmi](https://github.com/topjohnwu/Magisk/releases/tag/v31.1), SHA-256 `89cefac0…c6e7` |
| Cadangan tablet, kunci SSH | Unik dan rahasia, hanya ada di PC. **Jangan pernah di-commit** |

## Berdasarkan

[MCC45TR/uke-linux](https://github.com/MCC45TR/uke-linux) untuk kernel, firmware, dan paket hardware; COPR `nett00n/hyprland`; [Magisk](https://github.com/topjohnwu/Magisk). `uke-slot` menyertakan kode slot dari `uke-linux-hardware-support` (MIT) saat dikompilasi.
