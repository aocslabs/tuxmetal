# Peta kernel dan hardware

Kernel: `senemos-uke-linux-kernel-mainline-dev` **7.3.9-8** (rilis `7.3.9-8-unstable`) dari COPR `mcc45tr/uke-linux-dev`. Sumbernya ada di submodul `senemos-uke-kernel`, commit di [`sources.lock`](../sources.lock).

## Cara kernel ini menyala

| Hal | Nilai |
|---|---|
| Format | Android boot v4, hanya kernel, tanpa ramdisk terpisah |
| Initramfs | Tertanam di dalam kernel |
| Perintah kernel | Tertanam dan dipaksa (`CONFIG_CMDLINE_FORCE=y`). Argumen bootloader diabaikan, kecuali pemilih root |
| Pemilih root | `senemos.root=linux` di header boot, artinya `PARTLABEL=linux` |
| Image siap pakai | `/usr/lib/senemos/kernel-updates/<versi>/linux.img` di RPM `core`, tinggal diberi footer AVB |

## Driver per bagian

Kolom "Pad 7" berasal dari laporan proyek hulu. **Belum ada yang diuji di tablet ini.**

| Bagian | Driver | Pad 7 (laporan hulu) |
|---|---|---|
| Layar | `panel-xiaomi-o82`, `msm` | Jalan |
| GPU | `msm` + Mesa Freedreno/Turnip | Jalan |
| Layar sentuh | `nt36532-uke-touch` (Novatek NT36532) | Jalan |
| Penyimpanan | `ufs-qcom`, `phy-qcom-qmp-ufs` | Lihat catatan UFS |
| Wi-Fi | `ath12k` | Jalan |
| Bluetooth | `btqca` | Jalan |
| Audio USB-C / codec | `wcd939x` | Speaker dan mikrofon jalan, volume maksimum rendah |
| Baterai dan pengisian | `qcom_battmgr` | Sebagian |
| USB-C | `phy-msm-snps-eusb2-uke`, `wcd939x-uke-typec` | – |
| Sensor rotasi | SSC (`uke-ssc-sensors`), `st_lsm6dsx` | Jalan |
| Dekoder video | `qcom-iris` | – |
| Kamera | Belakang OV13B10, depan OV08D10 | Sebagian |
| Tidur | – | Lebih boros daripada Android |
| NFC, hibernasi, mengisi saat mati | – | Belum ada jaminan |

## Catatan UFS

Tablet ini memakai UFS **SK hynix** 128 GB. Di jenis ini root pernah berubah menjadi read-only ([issue 20](https://github.com/MCC45TR/uke-linux/issues/20)). Catatan perubahan kernel memuat perbaikan MCQ/doorbell UFS, tetapi uji tulis di tablet **wajib** dilakukan sebelum menyimpan data penting. Perhatikan `OCS error` di `dmesg`.

## Layanan yang diubah

| Unit | Perubahan | Alasan |
|---|---|---|
| `uke-userdata-stage`, `-accept`, `-fallback` | Dimatikan (mask) | Bisa menulis ke `boot_a` milik Android |
| `dnf*-automatic`, `packagekit-offline-update` | Dimatikan (mask) | Versi hanya berubah kalau diminta |
| `uke-bootmenu` | Terpasang, **belum diaktifkan** | Menunggu Linux terbukti menyala |
| `uke-devlink`, `sshd` | Aktif sementara | Akses dari PC saat penyiapan |
