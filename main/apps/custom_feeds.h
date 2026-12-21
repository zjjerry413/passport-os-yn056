// 自定义电台 / 自定义播客：手机配网页面下发，存 NVS，设备端读取。
// 电台保存名称 + 直播流地址；播客保存名称 + 喜马拉雅专辑 ID。
#pragma once

#include <cstddef>
#include <cstdint>

#include "apps/radio/radio_player.h"

inline constexpr std::size_t kMaxCustomRadios = 8;
inline constexpr std::size_t kMaxCustomPodcasts = 8;

struct CustomRadioEntry {
    char name[48];
    char url[256];
};

struct CustomPodcastEntry {
    char name[48];
    uint32_t album_id;
};

// 读取自定义电台，转换为收音机可直接安装的目录项。返回实际数量。
std::size_t custom_feeds_load_radio(RadioStation *stations, std::size_t capacity);
// 原始条目读取（供 HTTP API / 网页回显）。返回实际数量。
std::size_t custom_feeds_get_radios(CustomRadioEntry *out, std::size_t capacity);
std::size_t custom_feeds_get_podcasts(CustomPodcastEntry *out, std::size_t capacity);
// 写入（count 为 0 表示清空）。返回 true 表示成功落盘。
bool custom_feeds_set_radios(const CustomRadioEntry *items, std::size_t count);
bool custom_feeds_set_podcasts(const CustomPodcastEntry *items, std::size_t count);
