#ifndef webClient_h
#define webClient_h

// Weather data structures
struct weatherData {
	int utc_offset_seconds;
	int16_t elevation;
	float temperature;
	float apparent_temperature;
	uint8_t humidity;
	uint8_t weather_code;
	uint8_t cloud_cover;
	float pressure;
	float wind_speed;
	float wind_gusts;
	uint16_t wind_direction;
};

struct forecastData {
	uint8_t weather_code;
	float temperature_max;
	float temperature_min;
	float wind_speed;
	float wind_gusts;
	uint16_t wind_direction;
};

uint8_t weatherUpdate(uint8_t wType=0);
const char* generate_weather_string(char* a);
const char* generate_forecast_string(char* a);
int16_t weatherGetElevation();
float weatherGetTemperature();
int32_t weatherGetPressure();
uint32_t weather_icon_code(uint8_t code);
int add_temperature(char *buf, float t, bool units=true, bool dec=true);
int add_pressure(char *buf, float p);
int add_speed(char *buf, float v, bool units=true);
uint8_t quoteUpdate();
void quotePrepare(bool force=false);
uint8_t airAlertUpdate(bool forceDisplay=false);
void airAlertWebsocketLoop(bool forceDisplay=false);
bool airAlertWebsocketHasState();
bool airAlertHasState();
bool airAlertWebsocketConnected();
uint16_t airAlertCurrentFlags();
String airAlertThreatsText(uint16_t flags);
const char* airAlertSource();
int16_t airAlertWebsocketCloseReason();
const char* airAlertWebsocketLastError();
void airAlertReapplySettings();
void airAlertNotifyCurrent();
void airAlertWebActivity();
bool airAlertNightDisplayActive();
void airAlertPrepareNextDisplay();
void airAlertSoundLoop();

// Функції для роботи з регіонами
void airAlertRegionStateInit();
void airAlertRegionStateAdd(uint16_t region_id, uint16_t flags);
void airAlertRegionStateClear();
bool airAlertRegionStateChanged(uint16_t region_id);
uint16_t airAlertRegionStateGetFlags(uint16_t region_id);
uint8_t airAlertRegionStateGetCount();
uint8_t airAlertRegionStateGetLevel(uint16_t region_id);
uint16_t airAlertRegionStateGetAllFlags(uint8_t index);
uint16_t airAlertRegionStateGetAllId(uint8_t index);

extern const char* EMPTY PROGMEM;
extern const char* SPACE PROGMEM;
extern const char* PROGMEM txt_alert_no[LANGUAGES];
extern const char* PROGMEM txt_alert_dismiss[LANGUAGES];
extern const char* PROGMEM txt_alert_yellow[LANGUAGES];
extern const char* PROGMEM txt_alert_red[LANGUAGES];

#define Q_TEXT 0
#define Q_JSON 1
#define Q_XML 2

#define Q_GET 0
#define Q_POST 1

#define WEATHER 0	// текущая погода
#define FORECAST 1	// прогноз погоды

#define FORECAST_DAYS 3 // количество дней для прогноза погоды

extern weatherData wd;
extern forecastData fd[FORECAST_DAYS];

#endif