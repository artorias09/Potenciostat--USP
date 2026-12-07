#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Adafruit_ADS1X15.h>
#include <Adafruit_MCP4725.h>

Adafruit_ADS1115 ads;
Adafruit_MCP4725 dac;
WebServer server(80);

const char* AP_NAME = "PotenciostatoKelvin";

const int SDA_PIN = 21;
const int SCL_PIN = 22;

const uint8_t ADS_ADDR = 0x48;
const uint8_t DAC_ADDR = 0x62;

const float RF_OHM = 103000.0f;
const float DAC_VDD = 3.300f;

float VREF_SYS = 1.650000f;

const float ZERO_TOL_MV = 0.5f;
const float ZERO_GAIN = 0.80f;
const int ZERO_MAX_ITER = 15;

const int LEVEL_COUNT = 7;
const int SAMPLES_PER_LEVEL = 25;

const float levels_mV[LEVEL_COUNT] = {
  -200.0f,
  -100.0f,
  -50.0f,
  0.0f,
  50.0f,
  100.0f,
  200.0f
};

struct Sample {
  uint32_t t_us;
  int16_t level_mV;

  int16_t rawRE;
  int16_t rawTIA;
  int16_t rawWE;
  int16_t rawDAC;
};

const int TOTAL_SAMPLES =
  LEVEL_COUNT * SAMPLES_PER_LEVEL;

Sample samples[TOTAL_SAMPLES];

int sampleCount = 0;

bool running = false;
bool finished = false;
bool aborted = false;
volatile bool startRequested = false;

float finalE = 0.0f;
float finalI = 0.0f;
float finalDAC = 0.0f;

String lastMessage = "Pronto";

struct Measurement {
  int16_t rawRE;
  int16_t rawTIA;
  int16_t rawWE;
  int16_t rawDAC;

  float re_V;
  float tia_V;
  float we_V;
  float dac_V;

  float e_mV;
  float current_uA;
};

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Potenciostato</title>

<style>
body{
  font-family:Arial,sans-serif;
  max-width:620px;
  margin:auto;
  padding:20px;
  background:#f3f3f3;
}

.card{
  background:white;
  padding:18px;
  margin-bottom:15px;
  border-radius:8px;
}

button,a{
  width:100%;
  box-sizing:border-box;
  display:block;
  padding:12px;
  margin-top:10px;
  text-align:center;
  font-size:16px;
}

.value{
  font-size:20px;
  font-weight:bold;
}
</style>
</head>

<body>

<h2>Potenciostato</h2>

<div class="card">

<h3>Calibração do DAC</h3>

<p>
Teste automático em -200, -100, -50, 0,
+50, +100 e +200 mV.
</p>

<button onclick="startCalibration()">
Iniciar calibração
</button>

</div>

<div class="card">

Status:
<div class="value" id="status">Carregando...</div>

<br>

Amostras:
<div class="value" id="samples">0</div>

<br>

DAC final:
<div class="value">
<span id="dac">0</span> V
</div>

<br>

E final:
<div class="value">
<span id="e">0</span> mV
</div>

<br>

I final:
<div class="value">
<span id="i">0</span> uA
</div>

<a id="download"
   href="/download"
   style="display:none">
Baixar CSV
</a>

</div>

<script>

function startCalibration(){

  fetch("/start")
  .then(r => r.text())
  .then(t => {

    document.getElementById("status").innerText =
      "Calibração iniciada. Aguarde o Wi-Fi retornar.";

    document.getElementById("download").style.display =
      "none";
  });
}

function updateStatus(){

  fetch("/status")
  .then(r => r.json())
  .then(d => {

    document.getElementById("status").innerText =
      d.message;

    document.getElementById("samples").innerText =
      d.samples;

    document.getElementById("dac").innerText =
      d.dac.toFixed(6);

    document.getElementById("e").innerText =
      d.e.toFixed(3);

    document.getElementById("i").innerText =
      d.i.toFixed(6);

    if(d.finished){
      document.getElementById("download").style.display =
        "block";
    }

  })
  .catch(()=>{});
}

setInterval(updateStatus,1000);
updateStatus();

</script>

</body>
</html>
)rawliteral";

float rawToVolts(int16_t raw) {
  return raw * 0.000125f;
}

uint16_t voltageToDAC(float voltage) {

  if(voltage < 0.0f)
    voltage = 0.0f;

  if(voltage > DAC_VDD)
    voltage = DAC_VDD;

  return (uint16_t)(
    (voltage / DAC_VDD) *
    4095.0f +
    0.5f
  );
}

void setPotential_mV(float offset_mV) {

  float target =
    VREF_SYS +
    offset_mV / 1000.0f;

  dac.setVoltage(
    voltageToDAC(target),
    false
  );
}

Measurement measureSystem() {

  Measurement m;

  m.rawRE =
    ads.readADC_SingleEnded(0);

  m.rawTIA =
    ads.readADC_SingleEnded(1);

  m.rawWE =
    ads.readADC_SingleEnded(2);

  m.rawDAC =
    ads.readADC_SingleEnded(3);

  m.re_V =
    rawToVolts(m.rawRE);

  m.tia_V =
    rawToVolts(m.rawTIA);

  m.we_V =
    rawToVolts(m.rawWE);

  m.dac_V =
    rawToVolts(m.rawDAC);

  m.e_mV =
    (m.re_V - m.we_V) *
    1000.0f;

  m.current_uA =
    (
      (m.we_V - m.tia_V) /
      RF_OHM
    ) *
    1e6f;

  return m;
}

bool autoZero() {

  for(int i = 0; i < ZERO_MAX_ITER; i++) {

    setPotential_mV(0.0f);

    delay(300);

    Measurement m =
      measureSystem();

    if(fabs(m.e_mV) <= ZERO_TOL_MV) {

      setPotential_mV(0.0f);

      delay(500);

      return true;
    }

    VREF_SYS -=
      ZERO_GAIN *
      (m.e_mV / 1000.0f);
  }

  setPotential_mV(0.0f);

  delay(500);

  Measurement m =
    measureSystem();

  return fabs(m.e_mV) <= 2.0f;
}

void stopAccessPoint() {

  server.stop();

  WiFi.softAPdisconnect(true);

  WiFi.mode(WIFI_OFF);

  delay(200);
}

void startAccessPoint() {

  WiFi.mode(WIFI_AP);

  delay(100);

  WiFi.softAP(AP_NAME);

  delay(200);

  server.begin();
}

void saveSample(
  int16_t level_mV,
  uint32_t experimentStart
) {

  if(sampleCount >= TOTAL_SAMPLES)
    return;

  uint32_t t =
    micros() - experimentStart;

  Measurement m =
    measureSystem();

  Sample &s =
    samples[sampleCount];

  s.t_us =
    t;

  s.level_mV =
    level_mV;

  s.rawRE =
    m.rawRE;

  s.rawTIA =
    m.rawTIA;

  s.rawWE =
    m.rawWE;

  s.rawDAC =
    m.rawDAC;

  finalDAC =
    m.dac_V;

  finalE =
    m.e_mV;

  finalI =
    m.current_uA;

  sampleCount++;
}

void writeCSV() {

  if(LittleFS.exists("/dac_cal.csv"))
    LittleFS.remove("/dac_cal.csv");

  File file =
    LittleFS.open(
      "/dac_cal.csv",
      "w"
    );

  if(!file)
    return;

  file.println(
    "tempo_us,"
    "nivel_cmd_mV,"
    "DAC_target_V,"
    "DAC_meas_V,"
    "RE_V,"
    "WE_V,"
    "TIA_V,"
    "E_MEAS_mV,"
    "I_uA,"
    "RAW_RE,"
    "RAW_WE,"
    "RAW_TIA,"
    "RAW_DAC"
  );

  for(int i = 0; i < sampleCount; i++) {

    Sample &s =
      samples[i];

    float re =
      rawToVolts(s.rawRE);

    float we =
      rawToVolts(s.rawWE);

    float tia =
      rawToVolts(s.rawTIA);

    float dacV =
      rawToVolts(s.rawDAC);

    float e =
      (re - we) *
      1000.0f;

    float current =
      (
        (we - tia) /
        RF_OHM
      ) *
      1e6f;

    float dacTarget =
      VREF_SYS +
      s.level_mV / 1000.0f;

    file.print(s.t_us);
    file.print(",");

    file.print(s.level_mV);
    file.print(",");

    file.print(dacTarget,6);
    file.print(",");

    file.print(dacV,6);
    file.print(",");

    file.print(re,6);
    file.print(",");

    file.print(we,6);
    file.print(",");

    file.print(tia,6);
    file.print(",");

    file.print(e,3);
    file.print(",");

    file.print(current,6);
    file.print(",");

    file.print(s.rawRE);
    file.print(",");

    file.print(s.rawWE);
    file.print(",");

    file.print(s.rawTIA);
    file.print(",");

    file.println(s.rawDAC);
  }

  file.close();
}

void runCalibration() {

  running = true;
  finished = false;
  aborted = false;

  sampleCount = 0;

  lastMessage =
    "Preparando calibração";

  stopAccessPoint();

  delay(300);

  if(!autoZero()) {

    aborted = true;
    running = false;
    finished = true;

    lastMessage =
      "Abortado: autozero não convergiu";

    setPotential_mV(0.0f);

    startAccessPoint();

    return;
  }

  uint32_t experimentStart =
    micros();

  for(int level = 0;
      level < LEVEL_COUNT;
      level++) {

    float cmd =
      levels_mV[level];

    setPotential_mV(cmd);

    delay(500);

    for(int n = 0;
        n < SAMPLES_PER_LEVEL;
        n++) {

      saveSample(
        (int16_t)cmd,
        experimentStart
      );

      delay(20);
    }
  }

  setPotential_mV(0.0f);

  delay(500);

  Measurement finalM =
    measureSystem();

  finalDAC =
    finalM.dac_V;

  finalE =
    finalM.e_mV;

  finalI =
    finalM.current_uA;

  writeCSV();

  running = false;
  finished = true;

  lastMessage =
    "Calibração concluída";

  startAccessPoint();
}

void handleStart() {

  if(running || startRequested) {

    server.send(
      409,
      "text/plain",
      "Calibração já em andamento"
    );

    return;
  }

  finished = false;
  aborted = false;

  lastMessage =
    "Calibração iniciando";

  server.send(
    200,
    "text/plain",
    "OK"
  );

  delay(250);

  startRequested = true;
}

void handleStatus() {

  String json = "{";

  json += "\"running\":";
  json += running ? "true" : "false";
  json += ",";

  json += "\"finished\":";
  json += finished ? "true" : "false";
  json += ",";

  json += "\"aborted\":";
  json += aborted ? "true" : "false";
  json += ",";

  json += "\"samples\":";
  json += String(sampleCount);
  json += ",";

  json += "\"dac\":";
  json += String(finalDAC,6);
  json += ",";

  json += "\"e\":";
  json += String(finalE,3);
  json += ",";

  json += "\"i\":";
  json += String(finalI,6);
  json += ",";

  json += "\"message\":\"";
  json += lastMessage;
  json += "\"";

  json += "}";

  server.send(
    200,
    "application/json",
    json
  );
}

void handleDownload() {

  if(!LittleFS.exists("/dac_cal.csv")) {

    server.send(
      404,
      "text/plain",
      "CSV não encontrado"
    );

    return;
  }

  File file =
    LittleFS.open(
      "/dac_cal.csv",
      "r"
    );

  server.sendHeader(
    "Content-Disposition",
    "attachment; filename=calibracao_dac.csv"
  );

  server.streamFile(
    file,
    "text/csv"
  );

  file.close();
}

void setup() {

  Wire.begin(
    SDA_PIN,
    SCL_PIN
  );

  if(!ads.begin(ADS_ADDR)) {

    while(true) {
      delay(1000);
    }
  }

  ads.setGain(
    GAIN_ONE
  );

  ads.setDataRate(
    RATE_ADS1115_250SPS
  );

  if(!dac.begin(DAC_ADDR)) {

    while(true) {
      delay(1000);
    }
  }

  LittleFS.begin(true);

  setPotential_mV(0.0f);

  server.on(
    "/",
    []() {

      server.send_P(
        200,
        "text/html",
        PAGE
      );
    }
  );

  server.on(
    "/start",
    handleStart
  );

  server.on(
    "/status",
    handleStatus
  );

  server.on(
    "/download",
    handleDownload
  );

  startAccessPoint();
}

void loop() {

  server.handleClient();

  if(startRequested) {

    startRequested = false;

    runCalibration();
  }
}
