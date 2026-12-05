#pragma once
#include <cstdio>
extern bool g_log;
#define ESP_LOGE(tag, ...) do { if (g_log) { printf("  [E] "); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define ESP_LOGW(tag, ...) do { if (g_log) { printf("  [W] "); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define ESP_LOGCONFIG(tag, ...) do { } while (0)
#define LOG_PIN(prefix, pin) do { } while (0)
#define YESNO(b) ((b) ? "YES" : "NO")
