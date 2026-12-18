# Pemulihan

Masuk fastboot: matikan tablet, lalu tahan **Volume Bawah + Power**.

## Linux tidak menyala atau ingin langsung ke Android

```powershell
fastboot set_active a
```

```powershell
fastboot reboot
```

Bootloader seharusnya pindah sendiri ke slot lain setelah beberapa kali gagal, tetapi ini belum diuji.

## Root hilang atau Android tidak menyala setelah root

Flash `init_boot.img` asli dari ROM yang versinya **sama**:

```powershell
fastboot flash init_boot_a images\init_boot.img
```

## Membaca log Linux dari Android

Dengan root, partisi `linux` bisa dibaca dari Android:

```sh
su -c 'mkdir -p /data/local/tmp/l; mount -t ext4 -o ro,noload /dev/block/by-name/linux /data/local/tmp/l; ls /data/local/tmp/l/var/log/journal'
```

Salin foldernya ke PC lalu baca dengan `journalctl -D FOLDER -b`.

## Mengembalikan tata letak Xiaomi asli (menghapus Linux dan data Android)

1. Di Android yang di-root, tulis `sda-tail.bin` lalu `sda-head.bin` dari folder cadangan. Pakai pola `put` di `scripts/partition.sh`: tulis, baca ulang, bandingkan.
2. Masuk fastboot, jalankan `flash_all.bat` dari ROM resmi.

Bootloader punya kode untuk `fastboot flash partition:0 gpt_both0.bin`, tetapi skrip resmi melewatinya dan cara ini belum diuji di sini.

## Larangan

- **Jangan** menjalankan `flash_all_lock`. Mengunci bootloader dengan sistem yang diubah bisa membuat tablet tidak menyala.
- **Jangan** memakai ROM yang lebih lama dari `OS3.0.304.0` (anti-rollback).
- **Jangan** memasang pembaruan sistem Android selama Linux ada di slot B.
- **Jangan** menulis `persist` dari tablet lain. Isinya kalibrasi unik.
- `flash_all.bat` dijalankan dengan path lengkap, dan selalu menghapus data Android serta menimpa slot Linux.
