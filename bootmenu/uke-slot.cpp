// SPDX-License-Identifier: MIT
// uke-slot status|mark|a|b  -- thin CLI over the reviewed slot code of uke-linux-hardware-support.
// That project's own updater only switches to slots holding its kernels; slot A here holds Android.
#define main uke_kernel_update_main
#include "kernel-update.cpp"
#undef main

int main(int argc, char **argv) {
    try {
        const std::string cmd = argc == 2 ? argv[1] : "";
        need(cmd == "status" || cmd == "mark" || cmd == "a" || cmd == "b", "Usage: uke-slot status|mark|a|b");
        need(geteuid() == 0, "Root required");
        const auto controller = ufs_controller(fs::path("/sys/class/block") / partition("boot_a").first);
        auto bsg = ufs_bsg(controller);
        auto disks = metadata(controller, cmd != "status");
        const unsigned running = slot::current(read_text("/proc/cmdline"));
        const unsigned selected = slot::boot_lun(bsg.value) - 1;
        slot::Disk *boot = nullptr;
        for (auto &d : disks) if (d->gpt->parts.contains("boot_a")) boot = d->gpt.get();
        need(boot, "boot_a/boot_b metadata not found");
        for (auto &d : disks) d->gpt->require_selected(selected);

        if (cmd == "status") {
            std::cout << "running=" << "ab"[running] << " next=" << "ab"[selected] << '\n';
            for (const char *n : {"boot_a", "boot_b"}) {
                const auto f = boot->parts.at(n).attrs;
                std::cout << n << " successful=" << bool(f & slot::successful) << " unbootable=" << bool(f & slot::unbootable)
                          << " retries=" << ((f & slot::retries) >> 51) << '\n';
            }
            return 0;
        }
        CriticalSignals signals;
        if (cmd == "mark") {
            if (selected != running) { std::cout << "Other slot already selected; not marking\n"; return 0; }
            if (boot->parts.at(running ? "boot_b" : "boot_a").attrs & slot::successful) return 0;
            boot->success(running);
            try { boot->commit(); } catch (...) { boot->restore(); throw; }
            return 0;
        }
        const unsigned target = cmd == "b";
        if (selected == target) { std::cout << "Slot " << cmd << " already selected\n"; return 0; }
        need(!(boot->parts.at(target ? "boot_b" : "boot_a").attrs & slot::unbootable), "Target slot is marked unbootable");
        std::vector<SlotMetadata *> changed;
        for (auto &d : disks) if (d->gpt->prepare(selected, target)) changed.push_back(d.get());
        need(!changed.empty(), "No slot metadata to change");
        try {
            for (auto *d : changed) d->gpt->commit();
            (void)slot::boot_lun(bsg.value, target + 1);
        } catch (const std::exception &e) {
            for (auto *d : changed) d->gpt->restore();
            (void)slot::boot_lun(bsg.value, selected + 1);
            throw std::runtime_error(std::string("Switch failed, previous slot restored: ") + e.what());
        }
        std::cout << "Next boot: slot " << cmd << '\n';
    } catch (const std::exception &e) { std::cerr << "uke-slot: " << e.what() << '\n'; return 1; }
}
