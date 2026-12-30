#pragma once
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
static const char otaRoot[] = R"CERT(
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)CERT";
constexpr unsigned buildNumber = 200;
const char *site = "https://qwe203htb.github.io/QweAI/";
String digestExpected, otaVersion;
int imageSize = 0;
bool otaOpen(WiFiClientSecure &tls, HTTPClient &h, String file) {
  tls.setCACert(otaRoot);
  tls.setHandshakeTimeout(10);
  h.useHTTP10(true);
  h.setTimeout(12000);
  return h.begin(tls, String(site) + file) && h.GET() == 200;
}
void checkUpdate() {
  if (!online())
    return message("Подключите Wi-Fi");
  if (time(nullptr) < 1700000000)
    return message("Дождитесь синхронизации часов");
  FastCpu fast;
  status("Ищу обновления", "GitHub Pages");
  WiFiClientSecure tls;
  HTTPClient h;
  if (!otaOpen(tls, h,
               "ota.json?build=" + String(buildNumber) +
                   "&t=" + String(millis())) ||
      h.getSize() < 1 || h.getSize() > 1024)
    return message("Не удалось получить список обновлений.");
  JsonDocument j;
  if (deserializeJson(j, h.getStream()) || j["board"] != "m5stickc-plus2" ||
      !j["build"].is<unsigned>())
    return message("Несовместимый манифест");
  if (j["build"].as<unsigned>() <= buildNumber)
    return message("Установлена последняя версия");
  imageSize = j["size"] | 0;
  digestExpected = j["sha256"] | "";
  otaVersion = j["version"] | "";
  if (imageSize < 100000 || imageSize > 0x300000 ||
      digestExpected.length() != 64 ||
      strspn(digestExpected.c_str(), "0123456789abcdef") != 64 ||
      otaVersion.isEmpty())
    return message("Ошибка описания обновления");
  go(Upgrade);
}
void installUpdate() {
  FastCpu fast;
  RadioBurst radio;
  status("Загрузка...", "Не отключайте питание");
  WiFiClientSecure tls;
  HTTPClient h;
  const auto *part = esp_ota_get_next_update_partition(nullptr);
  if (!part || !otaOpen(tls, h, "ota.bin") || h.getSize() != imageSize)
    return message("Образ недоступен. Повторите проверку.");
  esp_ota_handle_t handle;
  if (esp_ota_begin(part, imageSize, &handle) != ESP_OK)
    return message("Ошибка раздела OTA");
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts_ret(&ctx, 0);
  static uint8_t bytes[2048];
  int done = 0, shown = -1;
  auto &stream = h.getStream();
  static_cast<Stream &>(stream).setTimeout(12000);
  while (done < imageSize) {
    int n = stream.readBytes(bytes, std::min(imageSize - done, 2048));
    if (n <= 0 || esp_ota_write(handle, bytes, n) != ESP_OK)
      break;
    mbedtls_sha256_update_ret(&ctx, bytes, n);
    done += n;
    int percent = done * 100 / imageSize;
    if (percent / 5 != shown) {
      shown = percent / 5;
      status("Установка " + String(percent) + "%", "Не выключайте стик");
    }
  }
  uint8_t sha[32];
  char hex[65];
  mbedtls_sha256_finish_ret(&ctx, sha);
  mbedtls_sha256_free(&ctx);
  for (int i = 0; i < 32; ++i)
    sprintf(hex + 2 * i, "%02x", sha[i]);
  if (done != imageSize || digestExpected != hex) {
    esp_ota_abort(handle);
    return message("Загрузка прервана или SHA-256 не совпала.");
  }
  if (esp_ota_end(handle) != ESP_OK ||
      esp_ota_set_boot_partition(part) != ESP_OK)
    return message("Ошибка проверки образа");
  status("Готово", "Перезапуск...");
  delay(500);
  ESP.restart();
}
