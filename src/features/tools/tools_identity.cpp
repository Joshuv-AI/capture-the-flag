#include "tools_identity.h"

#include <cstring>

#include "ctf_crypto.h"

#ifdef ARDUINO
#include <Preferences.h>
#include <esp_random.h>
#endif

namespace ctf {
namespace {

#ifndef ARDUINO
struct MemorySeedStore : SeedStore {
    bool has = false;
    uint8_t seed[32] = {0};
    bool load(uint8_t out[32]) override {
        if (!has) return false;
        std::memcpy(out, seed, 32);
        return true;
    }
    bool save(const uint8_t in[32]) override {
        std::memcpy(seed, in, 32);
        has = true;
        return true;
    }
};
MemorySeedStore g_mem_store;
SeedStore *g_store = &g_mem_store;

void host_entropy(uint8_t *out, std::size_t n) {
    // Host default: deterministic-but-distinct per process run is not
    // required — tests inject their own fill. Use a xorshift seeded
    // from the store address so two test identities differ.
    static uint64_t s = 0x9E3779B97F4A7C15ULL ^ reinterpret_cast<uintptr_t>(&g_mem_store);
    for (std::size_t i = 0; i < n; ++i) {
        s ^= s << 13; s ^= s >> 7; s ^= s << 17;
        out[i] = uint8_t(s >> 32);
    }
}
EntropyFill g_entropy = &host_entropy;
#else
struct NvsSeedStore : SeedStore {
    bool load(uint8_t out[32]) override {
        Preferences p;
        if (!p.begin("ctf_id", true)) return false;
        const std::size_t n = p.getBytes("seed", out, 32);
        p.end();
        return n == 32;
    }
    bool save(const uint8_t in[32]) override {
        Preferences p;
        if (!p.begin("ctf_id", false)) return false;
        const std::size_t n = p.putBytes("seed", in, 32);
        p.end();
        return n == 32;
    }
};
NvsSeedStore g_nvs_store;
SeedStore *g_store = &g_nvs_store;

void device_entropy(uint8_t *out, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) out[i] = uint8_t(esp_random() & 0xFF);
}
EntropyFill g_entropy = &device_entropy;
#endif

bool g_seed_ready = false;
uint8_t g_seed[32];
uint8_t g_pub[32];

} // namespace

void identity_set_entropy(EntropyFill fn) { if (fn) g_entropy = fn; }
void identity_set_store(SeedStore *store) {
    if (store) { g_store = store; g_seed_ready = false; }
}

bool identity_seed(uint8_t seed[32], bool *generated_out) {
    if (generated_out) *generated_out = false;
    if (g_seed_ready) {
        std::memcpy(seed, g_seed, 32);
        return true;
    }
    if (g_store->load(g_seed)) {
        g_seed_ready = true;
        ed25519_pubkey(g_seed, g_pub);
        std::memcpy(seed, g_seed, 32);
        return true;
    }
    // First run: generate on-device and persist before first use.
    uint8_t fresh[32];
    g_entropy(fresh, 32);
    if (!g_store->save(fresh)) return false;
    std::memcpy(g_seed, fresh, 32);
    g_seed_ready = true;
    ed25519_pubkey(g_seed, g_pub);
    if (generated_out) *generated_out = true;
    std::memcpy(seed, g_seed, 32);
    return true;
}

void identity_pubkey(uint8_t pub[32]) {
    uint8_t seed[32];
    identity_seed(seed);
    std::memcpy(pub, g_pub, 32);
}

std::string identity_fingerprint() {
    uint8_t pub[32];
    identity_pubkey(pub);
    char fp[17];
    ed25519_fingerprint(pub, fp);
    return std::string(fp, 16);
}

std::string identity_device_id() { return "ctf-" + identity_fingerprint(); }

} // namespace ctf
