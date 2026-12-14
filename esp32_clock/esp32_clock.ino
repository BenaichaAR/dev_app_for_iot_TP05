// TP05 - Clock synchronization between ESP32 boards (simple NTP)
// Upload this SAME code to every board.

#include <WiFi.h>
#include <WiFiUdp.h>

// ---------- Change these 3 lines ----------
const char* WIFI_NAME = "YOUR_WIFI";
const char* WIFI_PASSWORD = "YOUR_PASSWORD";
const char* PC_IP = "192.168.1.10";
// ------------------------------------------

const int PORT = 5005;

// All times are in microseconds (1 second = 1000000)
const int64_t ONE_SECOND = 1000000;
const int64_t SYNC_PERIOD = 5 * ONE_SECOND;
const int64_t MAX_ROUND_TRIP = 50000;  // 50 ms: slower answers are not accurate

WiFiUDP udp;
int64_t correction = 0;  // what we add to the internal clock
bool synced = false;
int64_t lastAsk = -SYNC_PERIOD;
int64_t lastSecond = 0;

// The synchronized clock = internal clock + correction
int64_t getTime() {
  return esp_timer_get_time() + correction;
}

void sendToPc(String message) {
  udp.beginPacket(PC_IP, PORT);
  udp.print(message);
  udp.endPacket();
}

// Step 1: ask the PC for the time. Message: "ASK T1"
void askTime() {
  int64_t T1 = getTime();
  sendToPc("ASK " + String(T1));
}

// Step 2: read the answer "T1 T2 T3" and correct the clock
void readAnswer() {
  if (udp.parsePacket() == 0) return;  // nothing received
  int64_t T4 = getTime();

  char text[100] = "";
  udp.read(text, sizeof(text) - 1);

  long long T1, T2, T3;
  if (sscanf(text, "%lld %lld %lld", &T1, &T2, &T3) != 3) return;

  int64_t offset = ((T2 - T1) + (T3 - T4)) / 2;
  int64_t roundTrip = (T4 - T1) - (T3 - T2);

  if (roundTrip < 0 || roundTrip > MAX_ROUND_TRIP) {
    Serial.println("Answer too slow, ignored");
    return;
  }

  correction = correction + offset;
  synced = true;
  Serial.printf("offset = %lld us, round trip = %lld us\n",
                (long long)offset, (long long)roundTrip);
}

// Step 3: at each new second, send "PULSE second" to the PC
void sendPulse() {
  int64_t second = getTime() / ONE_SECOND;
  if (second > lastSecond) {
    lastSecond = second;
    sendToPc("PULSE " + String(second));
  }
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  WiFi.setSleep(false);  // no power saving, so messages are not delayed
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nConnected, my IP is ");
  Serial.println(WiFi.localIP());

  udp.begin(PORT);
}

void loop() {
  // Ask for the time every 5 seconds
  if (esp_timer_get_time() - lastAsk >= SYNC_PERIOD) {
    lastAsk = esp_timer_get_time();
    askTime();
  }

  readAnswer();

  if (synced) sendPulse();
}
