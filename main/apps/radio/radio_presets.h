#pragma once
#include "radio_player.h"
#include "app_locale.h"

inline constexpr RadioStation kChinaVoice{"中国之声", PASSPORT_TR("央广 · 新闻综合", "央廣 · 新聞綜合"), "http://satellitepull.cnr.cn/live/wxzgzs/playlist.m3u8", 0};

// Shared presets: one catalog failure must not leave the radio with one station.
inline constexpr RadioStation kRadioPresets[] = {
#ifdef PASSPORT_RADIO_HLS_TEST
    {"经济之声", PASSPORT_TR("HLS测试 · TS/AAC", "HLS測試 · TS/AAC"), "http://ngcdn002.cnr.cn/live/jjzs/index.m3u8", 0},
    {"华语金曲", PASSPORT_TR("HLS测试 · AAC分片", "HLS測試 · AAC分片"), "http://ls.qingting.fm/live/3412131.m3u8?bitrate=64", 0},
    {"凤凰资讯", PASSPORT_TR("HLS测试 · TS/AAC", "HLS測試 · TS/AAC"), "http://playtv-live.ifeng.com/live/06OLEEWQKN4_audio.m3u8", 0},
    {"SomaFM", PASSPORT_TR("美国 · MP3测试", "美國 · MP3測試"), "https://ice6.somafm.com/groovesalad-128-mp3", 0},
    {"MANGORADIO", PASSPORT_TR("德国 · MP3测试", "德國 · MP3測試"), "https://mangoradio.stream.laut.fm/mangoradio", 0},
    kChinaVoice,
#else
    kChinaVoice,
    {"怀旧音乐", PASSPORT_TR("推荐电台 · 经典老歌", "推薦電台 · 經典老歌"), "http://lhttp.qingting.fm/live/4804/64k.mp3", 0},
    {"清晨音乐", PASSPORT_TR("推荐电台 · 轻松旋律", "推薦電台 · 輕鬆旋律"), "http://lhttp.qingting.fm/live/4915/64k.mp3", 0},
    {"两广之声", PASSPORT_TR("推荐电台 · 粤语音乐", "推薦電台 · 粵語音樂"), "http://lhttp.qingting.fm/live/20500149/64k.mp3", 0},
    {"羊城交通", PASSPORT_TR("推荐电台 · 城市资讯", "推薦電台 · 城市資訊"), "http://lhttp.qingting.fm/live/1262/64k.mp3", 0},
    {"第一财经", PASSPORT_TR("推荐电台 · 财经资讯", "推薦電台 · 財經資訊"), "http://lhttp.qingting.fm/live/276/64k.mp3", 0},
#endif
};

// CCTV 电视伴音（纯音频 HLS）。这些地址来自 radio-browser.info 的“伴音”分类，
// 均为仅含音频的 TS 分片（cctvN_audio/*.ts），适合无视频解码的收音机。
// 逐频道实测 cctv1..cctv17 全部返回 200 且为纯音频分片，这里按频道号完整收录。
inline constexpr RadioStation kTvAudioStations[] = {
    {"CCTV-1 综合", PASSPORT_TR("电视伴音 · 综合", "電視伴音 · 綜合"), "https://piccpndali.v.myalicdn.com/audio/cctv1_2.m3u8", 0},
    {"CCTV-2 财经", PASSPORT_TR("电视伴音 · 财经", "電視伴音 · 財經"), "https://piccpndali.v.myalicdn.com/audio/cctv2_2.m3u8", 0},
    {"CCTV-3 综艺", PASSPORT_TR("电视伴音 · 综艺", "電視伴音 · 綜藝"), "https://piccpndali.v.myalicdn.com/audio/cctv3_2.m3u8", 0},
    {"CCTV-4 中文国际", PASSPORT_TR("电视伴音 · 国际", "電視伴音 · 國際"), "https://piccpndali.v.myalicdn.com/audio/cctv4_2.m3u8", 0},
    {"CCTV-5 体育", PASSPORT_TR("电视伴音 · 体育", "電視伴音 · 體育"), "https://piccpndali.v.myalicdn.com/audio/cctv5_2.m3u8", 0},
    {"CCTV-6 电影", PASSPORT_TR("电视伴音 · 电影", "電視伴音 · 電影"), "https://piccpndali.v.myalicdn.com/audio/cctv6_2.m3u8", 0},
    {"CCTV-7 国防军事", PASSPORT_TR("电视伴音 · 军事", "電視伴音 · 軍事"), "https://piccpndali.v.myalicdn.com/audio/cctv7_2.m3u8", 0},
    {"CCTV-8 电视剧", PASSPORT_TR("电视伴音 · 电视剧", "電視伴音 · 電視劇"), "https://piccpndali.v.myalicdn.com/audio/cctv8_2.m3u8", 0},
    {"CCTV-9 纪录", PASSPORT_TR("电视伴音 · 纪录", "電視伴音 · 紀錄"), "https://piccpndali.v.myalicdn.com/audio/cctv9_2.m3u8", 0},
    {"CCTV-10 科教", PASSPORT_TR("电视伴音 · 科教", "電視伴音 · 科教"), "https://piccpndali.v.myalicdn.com/audio/cctv10_2.m3u8", 0},
    {"CCTV-11 戏曲", PASSPORT_TR("电视伴音 · 戏曲", "電視伴音 · 戲曲"), "https://piccpndali.v.myalicdn.com/audio/cctv11_2.m3u8", 0},
    {"CCTV-12 社会与法", PASSPORT_TR("电视伴音 · 法治", "電視伴音 · 法治"), "https://piccpndali.v.myalicdn.com/audio/cctv12_2.m3u8", 0},
    {"CCTV-13 新闻", PASSPORT_TR("电视伴音 · 新闻", "電視伴音 · 新聞"), "https://piccpndali.v.myalicdn.com/audio/cctv13_2.m3u8", 0},
    {"CCTV-14 少儿", PASSPORT_TR("电视伴音 · 少儿", "電視伴音 · 少兒"), "https://piccpndali.v.myalicdn.com/audio/cctv14_2.m3u8", 0},
    {"CCTV-15 音乐", PASSPORT_TR("电视伴音 · 音乐", "電視伴音 · 音樂"), "https://piccpndali.v.myalicdn.com/audio/cctv15_2.m3u8", 0},
    {"CCTV-16 奥林匹克", PASSPORT_TR("电视伴音 · 体育", "電視伴音 · 體育"), "https://piccpndali.v.myalicdn.com/audio/cctv16_2.m3u8", 0},
    {"CCTV-17 农业农村", PASSPORT_TR("电视伴音 · 农业", "電視伴音 · 農業"), "https://piccpndali.v.myalicdn.com/audio/cctv17_2.m3u8", 0},
    {"第一财经电视伴音", PASSPORT_TR("电视伴音 · 财经", "電視伴音 · 財經"), "http://a1live.livecdn.yicai.com/live/radio_tv.m3u8", 0},
};
