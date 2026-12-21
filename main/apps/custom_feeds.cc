#include "apps/custom_feeds.h"

#include <cstdio>
#include <cstring>

#include "esp_err.h"
#include "esp_log.h"
#include "nvs.h"

namespace {
// 定长有界拷贝,避免 -Wformat-truncation 把整个条目数组当作潜在超长源。
template <std::size_t N>
void copy_bounded(char (&dst)[N], const char *src) {
    std::size_t length = 0;
    while (length + 1 < N && src[length]) ++length;
    std::memcpy(dst, src, length);
    dst[length] = '\0';
}

const char *kTag = "custom_feeds";
const char *kNvsNamespace = "custom_feeds";
const char *kRadioKey = "radios";
const char *kPodcastKey = "podcasts";

// NVS blob 里保存的是定长结构数组，条目数存在 blob 的前 4 字节。
template <typename Entry>
std::size_t load_blob(const char *key, Entry *out, std::size_t capacity) {
    if (!out) return 0;
    nvs_handle_t handle;
    if (nvs_open(kNvsNamespace, NVS_READONLY, &handle) != ESP_OK) return 0;
    std::size_t length = 0;
    if (nvs_get_blob(handle, key, nullptr, &length) != ESP_OK || length < sizeof(uint32_t)) {
        nvs_close(handle);
        return 0;
    }
    // 用静态缓冲避免堆上大块分配（NVS 分区在内部 Flash）。
    static uint8_t buffer[kMaxCustomRadios > kMaxCustomPodcasts
                              ? sizeof(CustomRadioEntry) * kMaxCustomRadios + sizeof(uint32_t)
                              : sizeof(CustomPodcastEntry) * kMaxCustomPodcasts + sizeof(uint32_t)];
    if (length > sizeof(buffer)) {
        nvs_close(handle);
        return 0;
    }
    if (nvs_get_blob(handle, key, buffer, &length) != ESP_OK) {
        nvs_close(handle);
        return 0;
    }
    nvs_close(handle);
    uint32_t stored = 0;
    std::memcpy(&stored, buffer, sizeof(stored));
    const std::size_t max_entries = (length - sizeof(uint32_t)) / sizeof(Entry);
    if (stored > max_entries) stored = static_cast<uint32_t>(max_entries);
    const std::size_t count = stored < capacity ? stored : capacity;
    std::memcpy(out, buffer + sizeof(uint32_t), count * sizeof(Entry));
    return count;
}

template <typename Entry>
bool save_blob(const char *key, const Entry *items, std::size_t count, std::size_t capacity) {
    if (count > capacity) return false;
    static uint8_t buffer[kMaxCustomRadios > kMaxCustomPodcasts
                              ? sizeof(CustomRadioEntry) * kMaxCustomRadios + sizeof(uint32_t)
                              : sizeof(CustomPodcastEntry) * kMaxCustomPodcasts + sizeof(uint32_t)];
    const uint32_t stored = static_cast<uint32_t>(count);
    std::memcpy(buffer, &stored, sizeof(stored));
    if (count) std::memcpy(buffer + sizeof(uint32_t), items, count * sizeof(Entry));
    nvs_handle_t handle;
    if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
    const esp_err_t err = nvs_set_blob(handle, key, buffer, sizeof(uint32_t) + count * sizeof(Entry));
    const esp_err_t committed = err == ESP_OK ? nvs_commit(handle) : err;
    nvs_close(handle);
    if (committed != ESP_OK) ESP_LOGW(kTag, "save %s failed: %s", key, esp_err_to_name(committed));
    return committed == ESP_OK;
}
} // namespace

std::size_t custom_feeds_get_radios(CustomRadioEntry *out, std::size_t capacity) {
    return load_blob(kRadioKey, out, capacity);
}

std::size_t custom_feeds_get_podcasts(CustomPodcastEntry *out, std::size_t capacity) {
    return load_blob(kPodcastKey, out, capacity);
}

bool custom_feeds_set_radios(const CustomRadioEntry *items, std::size_t count) {
    return save_blob(kRadioKey, items, count, kMaxCustomRadios);
}

bool custom_feeds_set_podcasts(const CustomPodcastEntry *items, std::size_t count) {
    return save_blob(kPodcastKey, items, count, kMaxCustomPodcasts);
}

std::size_t custom_feeds_load_radio(RadioStation *stations, std::size_t capacity) {
    if (!stations || !capacity) return 0;
    CustomRadioEntry entries[kMaxCustomRadios] = {};
    const std::size_t count = custom_feeds_get_radios(entries, kMaxCustomRadios);
    std::size_t installed = 0;
    for (std::size_t i = 0; i < count && installed < capacity; ++i) {
        if (!entries[i].name[0] || !entries[i].url[0]) continue;
        RadioStation &station = stations[installed++];
        station = {};
        copy_bounded(station.name, entries[i].name);
        copy_bounded(station.description, "自定义电台 · 网络直播");
        copy_bounded(station.url, entries[i].url);
    }
    return installed;
}
