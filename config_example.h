#define SERVER_URL "https://your-server.example" // climatenet esp endpoint url
#define DEVICE "deviceX"                         // unique ID of this device

#define SLEEP_MINUTES 10                         // interval between measurements (min)
#define MEASURE_INTERVAL_MS 5000UL               // interval between sensor reads during a measurement (ms)
#define MEASURE_DURATION_MS 180000UL             // duration of a measurement (ms)
// that is, the device will measure climate data every MEASURE_INTERVAL_MS ms for MEASURE_DURATION_MS ms,
// then sleep for SLEEP_MINUTES min

#define WIFI_SSID "my-wifi"                      // Wi-Fi network SSID (name)
#define WIFI_PASS "mysecretpassword"             // Wi-Fi password
