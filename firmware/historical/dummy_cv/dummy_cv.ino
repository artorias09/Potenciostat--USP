#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Adafruit_MCP4725.h>
#include <Adafruit_ADS1X15.h>

Adafruit_MCP4725 dac;
Adafruit_ADS1115 ads;
WebServer server(80);

const char* AP_SSID = "PotenciostatoKelvin";

const float DAC_VCC = 3.280f;
const float ADS_LSB = 0.000125f;

const float RF_OHM = 103000.0f;
const float RDUMMY_OHM = 9950.0f;

const float STEP_V = 0.001f;
const float SCAN_RATE_V_S = 0.010f;

const int NUM_CYCLES = 3;

const uint32_t STEP_US =
  (uint32_t)((STEP_V / SCAN_RATE_V_S) * 1000000.0f);

const int POINTS_PER_CYCLE = 201;
const int TOTAL_POINTS = POINTS_PER_CYCLE * NUM_CYCLES;

struct Sample {
  uint32_t t_us;

  int16_t e_cmd_mV;

  uint16_t dac_code;

  int16_t raw_a0;
  int16_t raw_a1;
  int16_t raw_a2;

  uint8_t cycle;
};

Sample* dataBuffer = nullptr;

int sampleIndex = 0;

bool running = false;
bool finished = false;

float dacCenter = 1.650f;
float zeroErrorFinal_mV = 0.0f;

// ============================================================
// DAC
// ============================================================

uint16_t voltageToDacCode(float v) {

  long code =
    lroundf(
      (v / DAC_VCC) * 4095.0f
    );

  if (code < 0) {
    code = 0;
  }

  if (code > 4095) {
    code = 4095;
  }

  return (uint16_t)code;
}

void setDacVoltage(float v) {

  dac.setVoltage(
    voltageToDacCode(v),
    false
  );
}

// ============================================================
// ADS1115
// primeira leitura descartada após troca de canal
// ============================================================

int16_t readChannelStable(uint8_t channel) {

  ads.readADC_SingleEnded(channel);

  delayMicroseconds(500);

  return ads.readADC_SingleEnded(channel);
}

// ============================================================
// Wi-Fi
// ============================================================

void startAP() {

  WiFi.mode(WIFI_AP);

  WiFi.softAP(
    AP_SSID
  );

  delay(300);
}

void stopAP() {

  server.stop();

  WiFi.softAPdisconnect(true);

  WiFi.mode(WIFI_OFF);

  delay(300);
}

// ============================================================
// Mede potencial E = X - WE
// ============================================================

float measurePotentialError() {

  const int N = 12;

  float sum = 0.0f;

  for (int i = 0; i < N; i++) {

    int16_t rawX =
      readChannelStable(0);

    int16_t rawWE =
      readChannelStable(2);

    float xV =
      rawX * ADS_LSB;

    float weV =
      rawWE * ADS_LSB;

    sum +=
      (xV - weV);

    delay(10);
  }

  return
    sum / (float)N;
}

// ============================================================
// AUTOZERO
// ============================================================

bool performAutozero() {

  dacCenter = 1.650f;

  const int MAX_ITERATIONS = 12;

  const float ZERO_TOLERANCE =
    0.00075f;

  const float MIN_CENTER =
    1.450f;

  const float MAX_CENTER =
    1.850f;

  for (
    int iteration = 0;
    iteration < MAX_ITERATIONS;
    iteration++
  ) {

    setDacVoltage(
      dacCenter
    );

    delay(700);

    float error =
      measurePotentialError();

    zeroErrorFinal_mV =
      error * 1000.0f;

    if (
      fabs(error) <=
      ZERO_TOLERANCE
    ) {

      return true;
    }

    // X acompanha aproximadamente 1:1 o DAC.
    // Se E = X - WE está positivo,
    // reduzimos o centro do DAC.
    dacCenter -= error;

    if (
      dacCenter <
      MIN_CENTER
    ) {

      dacCenter =
        MIN_CENTER;
    }

    if (
      dacCenter >
      MAX_CENTER
    ) {

      dacCenter =
        MAX_CENTER;
    }
  }

  // mede erro final mesmo se não atingir tolerância
  setDacVoltage(
    dacCenter
  );

  delay(700);

  float finalError =
    measurePotentialError();

  zeroErrorFinal_mV =
    finalError * 1000.0f;

  return (
    fabs(finalError) <=
    0.002f
  );
}

// ============================================================
// TRAJETÓRIA
// 0 -> +50 -> -50 -> 0 mV
// ============================================================

int16_t getCommandMV(
  int pointWithinCycle
) {

  // 0 -> +50
  if (
    pointWithinCycle <= 50
  ) {

    return
      pointWithinCycle;
  }

  // +49 -> -50
  if (
    pointWithinCycle <= 150
  ) {

    int idx =
      pointWithinCycle - 51;

    return
      49 - idx;
  }

  // -49 -> 0
  int idx =
    pointWithinCycle - 151;

  return
    -49 + idx;
}

// ============================================================
// AQUISIÇÃO
// ============================================================

void acquirePoint(
  uint8_t cycle,
  int16_t eCmd_mV,
  uint32_t t0
) {

  float eCmd_V =
    eCmd_mV / 1000.0f;

  float dacTarget =
    dacCenter + eCmd_V;

  uint16_t dacCode =
    voltageToDacCode(
      dacTarget
    );

  dac.setVoltage(
    dacCode,
    false
  );

  // A0 = X / p14
  int16_t a0 =
    readChannelStable(0);

  // A1 = TIA / p7
  int16_t a1 =
    readChannelStable(1);

  // A2 = WE / p6
  int16_t a2 =
    readChannelStable(2);

  if (
    sampleIndex <
    TOTAL_POINTS
  ) {

    dataBuffer[sampleIndex].t_us =
      micros() - t0;

    dataBuffer[sampleIndex].e_cmd_mV =
      eCmd_mV;

    dataBuffer[sampleIndex].dac_code =
      dacCode;

    dataBuffer[sampleIndex].raw_a0 =
      a0;

    dataBuffer[sampleIndex].raw_a1 =
      a1;

    dataBuffer[sampleIndex].raw_a2 =
      a2;

    dataBuffer[sampleIndex].cycle =
      cycle;

    sampleIndex++;
  }
}

// ============================================================
// CSV
// ============================================================

void saveCSV() {

  File f =
    LittleFS.open(
      "/dummy_cv_autozero.csv",
      "w"
    );

  if (!f) {
    return;
  }

  f.print("# dac_center_v=");
  f.println(
    dacCenter,
    6
  );

  f.print("# zero_error_final_mV=");
  f.println(
    zeroErrorFinal_mV,
    6
  );

  f.println(
    "t_s,"
    "cycle,"
    "e_cmd_mV,"
    "dac_code,"
    "x_v,"
    "we_v,"
    "tia_v,"
    "e_meas_mV,"
    "i_meas_uA,"
    "i_dummy_expected_uA"
  );

  for (
    int i = 0;
    i < sampleIndex;
    i++
  ) {

    float t =
      dataBuffer[i].t_us /
      1000000.0f;

    float xV =
      dataBuffer[i].raw_a0 *
      ADS_LSB;

    float tiaV =
      dataBuffer[i].raw_a1 *
      ADS_LSB;

    float weV =
      dataBuffer[i].raw_a2 *
      ADS_LSB;

    float eMeasured =
      xV - weV;

    float current =
      (weV - tiaV) /
      RF_OHM;

    float expectedCurrent =
      eMeasured /
      RDUMMY_OHM;

    f.print(
      t,
      6
    );

    f.print(",");

    f.print(
      dataBuffer[i].cycle
    );

    f.print(",");

    f.print(
      dataBuffer[i].e_cmd_mV
    );

    f.print(",");

    f.print(
      dataBuffer[i].dac_code
    );

    f.print(",");

    f.print(
      xV,
      6
    );

    f.print(",");

    f.print(
      weV,
      6
    );

    f.print(",");

    f.print(
      tiaV,
      6
    );

    f.print(",");

    f.print(
      eMeasured *
      1000.0f,
      6
    );

    f.print(",");

    f.print(
      current *
      1000000.0f,
      6
    );

    f.print(",");

    f.println(
      expectedCurrent *
      1000000.0f,
      6
    );
  }

  f.close();
}

// ============================================================
// CV
// ============================================================

void runDummyCV() {

  if (running) {
    return;
  }

  running = true;
  finished = false;

  stopAP();

  // ----------------------------------------------------------
  // AUTOZERO
  // ----------------------------------------------------------

  bool zeroOk =
    performAutozero();

  if (!zeroOk) {

    // Não aborta imediatamente:
    // se ficou dentro de ~2 mV,
    // ainda podemos registrar o teste.
  }

  // ----------------------------------------------------------
  // RAM
  // ----------------------------------------------------------

  dataBuffer =
    (Sample*)malloc(
      TOTAL_POINTS *
      sizeof(Sample)
    );

  if (
    dataBuffer ==
    nullptr
  ) {

    running = false;

    startAP();

    server.begin();

    return;
  }

  sampleIndex = 0;

  // ----------------------------------------------------------
  // CV
  // ----------------------------------------------------------

  uint32_t t0 =
    micros();

  uint32_t nextPointTime =
    t0;

  for (
    int cycle = 1;
    cycle <= NUM_CYCLES;
    cycle++
  ) {

    for (
      int p = 0;
      p < POINTS_PER_CYCLE;
      p++
    ) {

      while (
        (int32_t)(
          micros() -
          nextPointTime
        ) < 0
      ) {

        delayMicroseconds(50);
      }

      int16_t eCmd_mV =
        getCommandMV(p);

      acquirePoint(
        cycle,
        eCmd_mV,
        t0
      );

      nextPointTime +=
        STEP_US;
    }
  }

  // ----------------------------------------------------------
  // RETORNO AO ZERO
  // ----------------------------------------------------------

  setDacVoltage(
    dacCenter
  );

  delay(500);

  // ----------------------------------------------------------
  // SALVA
  // ----------------------------------------------------------

  saveCSV();

  free(
    dataBuffer
  );

  dataBuffer =
    nullptr;

  running = false;
  finished = true;

  startAP();

  server.begin();
}

// ============================================================
// DASHBOARD
// ============================================================

String pageHTML() {

  String html;

  html +=
    "<!DOCTYPE html>";

  html +=
    "<html>";

  html +=
    "<head>";

  html +=
    "<meta charset='utf-8'>";

  html +=
    "<meta name='viewport' "
    "content='width=device-width,"
    "initial-scale=1'>";

  html +=
    "<title>Dummy CV Autozero</title>";

  html +=
    "<style>";

  html +=
    "body{"
    "font-family:Arial;"
    "margin:40px;"
    "background:#f5f5f5;"
    "color:#222;"
    "}";

  html +=
    ".box{"
    "max-width:650px;"
    "margin:auto;"
    "background:white;"
    "padding:25px;"
    "border-radius:10px;"
    "}";

  html +=
    "button{"
    "padding:14px 22px;"
    "font-size:16px;"
    "cursor:pointer;"
    "}";

  html +=
    "a{"
    "display:inline-block;"
    "margin-top:20px;"
    "}";

  html +=
    "</style>";

  html +=
    "</head>";

  html +=
    "<body>";

  html +=
    "<div class='box'>";

  html +=
    "<h2>"
    "Dummy Cell CV + Autozero"
    "</h2>";

  html +=
    "<p>"
    "A0 = X bufferizado"
    "</p>";

  html +=
    "<p>"
    "A1 = TIA"
    "</p>";

  html +=
    "<p>"
    "A2 = WE"
    "</p>";

  html +=
    "<p>"
    "A3 = reservado ao LTC2400"
    "</p>";

  html +=
    "<hr>";

  html +=
    "<p>"
    "Dummy = 9.95 kOhm"
    "</p>";

  html +=
    "<p>"
    "Rf = 103 kOhm"
    "</p>";

  html +=
    "<p>"
    "Faixa = -50 a +50 mV"
    "</p>";

  html +=
    "<p>"
    "Scan rate = 10 mV/s"
    "</p>";

  html +=
    "<p>"
    "Passo = 1 mV"
    "</p>";

  html +=
    "<p>"
    "Ciclos = 3"
    "</p>";

  if (running) {

    html +=
      "<p>"
      "Experimento em andamento."
      "</p>";

  } else if (finished) {

    html +=
      "<p>"
      "Experimento concluido."
      "</p>";

    html +=
      "<p>";

    html +=
      "Centro DAC final: ";

    html +=
      String(
        dacCenter,
        6
      );

    html +=
      " V";

    html +=
      "</p>";

    html +=
      "<p>";

    html +=
      "Erro zero final: ";

    html +=
      String(
        zeroErrorFinal_mV,
        3
      );

    html +=
      " mV";

    html +=
      "</p>";

    html +=
      "<a href='/download'>"
      "Baixar dummy_cv_autozero.csv"
      "</a>";

  } else {

    html +=
      "<form "
      "action='/start' "
      "method='POST'>";

    html +=
      "<button "
      "type='submit'>";

    html +=
      "Iniciar CV";

    html +=
      "</button>";

    html +=
      "</form>";
  }

  html +=
    "</div>";

  html +=
    "</body>";

  html +=
    "</html>";

  return html;
}

// ============================================================
// ROTAS
// ============================================================

void handleRoot() {

  server.send(
    200,
    "text/html",
    pageHTML()
  );
}

void handleStart() {

  server.send(
    200,
    "text/html",

    "<html>"
    "<body>"
    "<h3>"
    "Experimento iniciado."
    "</h3>"
    "<p>"
    "Primeiro sera executado "
    "o autozero."
    "</p>"
    "<p>"
    "Depois sera executada "
    "a CV."
    "</p>"
    "<p>"
    "O Wi-Fi sera desligado "
    "durante a aquisicao."
    "</p>"
    "<p>"
    "Reconecte ao "
    "PotenciostatoKelvin "
    "apos aproximadamente "
    "70 segundos."
    "</p>"
    "</body>"
    "</html>"
  );

  delay(800);

  runDummyCV();
}

void handleDownload() {

  if (
    !LittleFS.exists(
      "/dummy_cv_autozero.csv"
    )
  ) {

    server.send(
      404,
      "text/plain",
      "Arquivo nao encontrado."
    );

    return;
  }

  File f =
    LittleFS.open(
      "/dummy_cv_autozero.csv",
      "r"
    );

  server.streamFile(
    f,
    "text/csv"
  );

  f.close();
}

// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial.begin(
    115200
  );

  Wire.begin(
    21,
    22
  );

  dac.begin(
    0x62
  );

  ads.begin(
    0x48
  );

  ads.setGain(
    GAIN_ONE
  );

  LittleFS.begin(
    true
  );

  setDacVoltage(
    1.650f
  );

  startAP();

  server.on(
    "/",
    HTTP_GET,
    handleRoot
  );

  server.on(
    "/start",
    HTTP_POST,
    handleStart
  );

  server.on(
    "/download",
    HTTP_GET,
    handleDownload
  );

  server.begin();
}

// ============================================================
// LOOP
// ============================================================

void loop() {

  if (
    WiFi.getMode() !=
    WIFI_OFF
  ) {

    server.handleClient();
  }
}
