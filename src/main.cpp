#include <link.h>
#include <dlfcn.h>
#include <android/log.h>
#include <atomic>
#include <cstdint>
#include <cstring>

#include "mod_offsets.h"

// If your AML SDK provides aml.h / mod.h, include them and use its hook macros.
// #include <aml.h>
// #include <mod.h>

#define LOG_TAG "PersonalDriverAML"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

struct ModState {
    std::atomic<bool> enabled{true};
    uintptr_t gtasa_base{0};
    void* tracked_vehicle{nullptr};
    void* chauffeur_ped{nullptr};
};

ModState g_state;

int phdr_callback(struct dl_phdr_info* info, size_t, void* data) {
    if (!info->dlpi_name) return 0;
    if (std::strstr(info->dlpi_name, "libGTASA.so") != nullptr) {
        *static_cast<uintptr_t*>(data) = static_cast<uintptr_t>(info->dlpi_addr);
        return 1;
    }
    return 0;
}

uintptr_t find_gtasa_base() {
    uintptr_t base = 0;
    dl_iterate_phdr(phdr_callback, &base);
    return base;
}

// Hook target signature placeholder: replace with verified 2.00 ARM32 CVehicle::ProcessControl
using VehicleProcessControlFn = void(*)(void* self);
VehicleProcessControlFn orig_Vehicle_ProcessControl = nullptr;

void hook_Vehicle_ProcessControl(void* self) {
    if (orig_Vehicle_ProcessControl) {
        orig_Vehicle_ProcessControl(self);
    }

    if (!g_state.enabled.load(std::memory_order_acquire) || self == nullptr) {
        return;
    }

    // Gate custom seat/render synchronization behind verified offsets in mod_offsets.h.
    if (Offsets::kVehicleProcessControlRva == 0 || Offsets::kDriverPedOffset == 0) {
        return;
    }

    auto* base_bytes = static_cast<uint8_t*>(self);
    void* driver = nullptr;
    std::memcpy(&driver, base_bytes + Offsets::kDriverPedOffset, sizeof(driver));
    (void)driver;
}

} // namespace

extern "C" {

__attribute__((visibility("default")))
const char* GetModName() { return "Personal Driver Mod"; }

__attribute__((visibility("default")))
const char* GetModVersion() { return "0.1.0-2.00-arm32"; }

__attribute__((visibility("default")))
void OnModLoad() {
    g_state.gtasa_base = find_gtasa_base();
    if (g_state.gtasa_base == 0) {
        LOGE("libGTASA.so not mapped yet; deferring hook setup.");
        return;
    }
    LOGI("Loaded Personal Driver Mod. libGTASA.so base=0x%lx",
         static_cast<unsigned long>(g_state.gtasa_base));

    // Register hook via AML interface (e.g. aml->Hook((void*)(base + rva), ...))
    // once Offsets::kVehicleProcessControlRva and seat/passenger offsets are verified.
}

} // extern "C"
