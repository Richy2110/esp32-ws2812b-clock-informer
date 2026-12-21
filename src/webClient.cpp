/*
Различные запросы из Internet
Погода: https://open-meteo.com/
Цитаты: https://generator-online.com/

Всё в кучу потому, что запросы в общем-то аналогичные и не хочется размазывать один код по разным файлам. Так делать не хорошо.
*/

#include <Arduino.h>
#ifdef ESP32
#include <HTTPClient.h>
#else // ESP8266
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#endif
#include <WiFiClientSecure.h>
#include <WiFiClient.h>
#include <base64.h>
#include <ArduinoJson.h>
#include "defines.h"
#include "webClient.h"
#include "settings.h"
#include "ntp.h"
#include "webClient_translation.h"
#include "weather_icons.h"
#include "jaam_regions.h"
#include <StringConverters.h>
#include "runningText.h"
#include "dfplayer.h"
#include "telegram.h"

#ifdef ESP32
WiFiClientSecure WEB_S;
#endif
#ifdef ESP8266
BearSSL::WiFiClientSecure WEB_S;
#endif
WiFiClient WEB_P;
HTTPClient httpReq;

Quote_Server quote;

bool fl_https_notInit = true;

void https_Init() {
	#ifdef ESP8266
	WEB_S.setBufferSizes(1536, 256);
	#endif
	WEB_S.setInsecure();
	fl_https_notInit = false;
}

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
} wd;

struct forecastData {
	uint8_t weather_code;
	float temperature_max;
	float temperature_min;
	float wind_speed;
	float wind_gusts;
	uint16_t wind_direction;
} fd[FORECAST_DAYS];

const char* EMPTY PROGMEM = "";
const char* SPACE PROGMEM = " ";
const char* DOTS PROGMEM = "\xe2\x80\xa6";
const char* SPSTR PROGMEM = " %s ";
const char* SPSTR1 PROGMEM = " %s";

/*
0 	Clear sky
1, 2, 3 	Mainly clear, partly cloudy, and overcast
45, 48 	Fog and depositing rime fog
51, 53, 55 	Drizzle: Light, moderate, and dense intensity
56, 57 	Freezing Drizzle: Light and dense intensity
61, 63, 65 	Rain: Slight, moderate and heavy intensity
66, 67 	Freezing Rain: Light and heavy intensity
71, 73, 75 	Snow fall: Slight, moderate, and heavy intensity
77 	Snow grains
80, 81, 82 	Rain showers: Slight, moderate, and violent
85, 86 	Snow showers slight and heavy
95 * 	Thunderstorm: Slight or moderate
96, 99 * 	Thunderstorm with slight and heavy hail
*/

// расшифровка кода погоды
const char* descript_weather_code(uint8_t code) {

	switch (code) {
		case 0: // Ясно
			return txt_w0[gs.language];
		case 1: // Почти ясно
			return txt_w1[gs.language];
		case 2: // Переменная облачность
			return txt_w2[gs.language];
		case 3: // Облачно
			return txt_w3[gs.language];
		case 45: // Туман
			return txt_w45[gs.language];
		case 48: // Оседающий туман
			return txt_w48[gs.language];
		case 51: // Мряка
			return txt_w51[gs.language];
		case 53: // Лёгкая морось
			return txt_w53[gs.language];
		case 55: // Морось
			return txt_w55[gs.language];
		case 56: // Оседающий иней
			return txt_w56[gs.language];
		case 57: // Сильный иней
			return txt_w57[gs.language];
		case 61: // Небольшой дождь
			return txt_w61[gs.language];
		case 63: // Дождь
			return txt_w63[gs.language];
		case 65: // Сильный дождь
			return txt_w65[gs.language];
		case 66: // Небольшое оледенение
			return txt_w66[gs.language];
		case 67: // Оледенение
			return txt_w67[gs.language];
		case 71: // Небольшой снег
			return txt_w71[gs.language];
		case 73: // Снег
			return txt_w73[gs.language];
		case 75: // Сильный снег
			return txt_w75[gs.language];
		case 77: // Град
			return txt_w77[gs.language];
		case 80: // Небольшой ливень
			return txt_w80[gs.language];
		case 81: // Ливень
			return txt_w81[gs.language];
		case 82: // Сильный ливень
			return txt_w82[gs.language];
		case 85: // Снегопад
			return txt_w85[gs.language];
		case 86: // Сильный снегопад
			return txt_w86[gs.language];
		case 95: // Небольшая гроза
			return txt_w95[gs.language];
		case 96: // Гроза
			return txt_w96[gs.language];
		case 99: // Сильная гроза
			return txt_w99[gs.language];

		default: // непонятно
			return txt_w100[gs.language];
	}
}

uint32_t weather_icon_code(uint8_t code) {
	switch(code) {
		case 0:
			return Icons::Sunny; // Солнечно
		case 1:
			return Icons::MostlyClear; // Почти чисто
		case 2:
			return Icons::PartlyCloudy; // Переменная облачность
		case 3:
			return Icons::Cloudy; // Пасмурно
		case 45:
		case 48:
			return Icons::Foggy; // Туман
		case 51:
		case 53:
		case 55:
		case 56:
		case 57:
			return Icons::Umbrella; // Небольшой дождь
		case 61:
		case 63:
		case 65:
		case 66:
		case 67:
		case 80:
		case 81:
		case 82:
			return Icons::Rain; // Дождь / Ливень
		case 71:
		case 73:
		case 75:
		case 77:
		case 85:
		case 86:
			return Icons::Snow; // Снег
		case 95:
		case 96:
		case 99:
			return Icons::Thunderstorm; // Гроза
		default:
			return (uint32_t)'?'; // WEATHER_ICON_UNKNOWN;
	}
}

int add_temperature(char *buf, float t, bool units, bool dec) {
	switch (ws.u_t)	{ // " %+0.1f°C" если нужен плюс перед цифрой
		case 1: // Фаренгейта
			return sprintf_P(buf, dec?PSTR("%0.1f%S"):PSTR("%1.0f%S"), t*1.8+32, units?PSTR("°F"):EMPTY); 
		case 2: // Кельвина
			return sprintf_P(buf, PSTR("%1.0f%S"), t+273.15, units?PSTR("K"):EMPTY); 
		default: // Целься
			return sprintf_P(buf, dec?PSTR("%+1.1f%S"):PSTR("%+1.0f%S"), t, units?PSTR("°C"):EMPTY); 
	}
}

int add_pressure(char *buf, float p) {
	switch (ws.u_p)	{
		case 1: // kPa
			return sprintf_P(buf, PSTR("%1.1f kPa"), p/10);
		case 2: // Pa
			return sprintf_P(buf, PSTR("%1.0f Pa"), p*100);
		case 3: // mbar
			return sprintf_P(buf, PSTR("%1.0f mbar"), p);
		case 4: // inHg
			return sprintf_P(buf, PSTR("%1.2f inHg"), p*0.02953);
		case 5: // mmHg
			return sprintf_P(buf, PSTR("%1.0f mmHg"), p*0.750063755);
		default: // hPa
			return sprintf_P(buf, PSTR("%1.0f hPa"), p);
	}
}

int add_speed(char *buf, float v, bool units) {
	const char* T = units?PSTR("%1.0f%S"):PSTR("%1.0f");
	switch (ws.u_v)	{
		case 1: // km/h
			return sprintf_P(buf, T, v*3.6, units?txt_wind_speedKM[gs.language]:EMPTY);
		case 2: // mph
			return sprintf_P(buf, T, v*2.2369, units?PSTR("mph"):EMPTY);
		case 3: // kn
			return sprintf_P(buf, T, v*1.9438, units?txt_wind_speedK[gs.language]:EMPTY);
		default: // m/s
			return sprintf_P(buf, T, v, units?txt_wind_speed[gs.language]:EMPTY);
	}
}

// создание строки состояния погоды на основе ответа от сервера
const char* generate_weather_string(char* a) {
	char* pos = a;
	pos += sprintf_P(pos, txt_weather[gs.language]);

	if (ws.weather_icon) {
		pos += sprintf_P(pos, SPSTR1, utf8_to_str(weather_icon_code(wd.weather_code)));
	}
	if (ws.weather_code) {
		pos += sprintf_P(pos, SPACE);
		pos += sprintf_P(pos, descript_weather_code(wd.weather_code), wd.weather_code);
	}
	if (ws.temperature) {
		pos += sprintf_P(pos, SPACE);
		pos += add_temperature(pos, wd.temperature);
	}
	if (ws.a_temperature) {
		pos += sprintf_P(pos, SPSTR, txt_apparent[gs.language]);
		pos += add_temperature(pos, wd.apparent_temperature);
	}
	if (ws.humidity) pos += sprintf_P(pos, PSTR(" %s %u%%"), txt_humidity[gs.language], wd.humidity);
	if (ws.cloud) pos += sprintf_P(pos, PSTR(" %s %u%%"), txt_cloud[gs.language], wd.cloud_cover);
	if (ws.pressure) {
		pos += sprintf_P(pos, SPSTR, txt_pressure[gs.language]);
		pos += add_pressure(pos, wd.pressure);
	}
	if (ws.wind_speed && wd.wind_speed < 2) pos += sprintf_P(pos, txt_calm[gs.language]);
	else {
		if (ws.wind_speed) {
			pos += sprintf_P(pos, SPSTR, txt_wind[gs.language]);
			pos += add_speed(pos, wd.wind_speed, !ws.wind_gusts);
			if (ws.wind_gusts) {
				pos += sprintf_P(pos, DOTS);
				pos += add_speed(pos, wd.wind_gusts);
			}
		}
		if (ws.wind_direction) pos += sprintf_P(pos, PSTR(" %s %i\xc2\xb0"), txt_direction[gs.language], wd.wind_direction);
		if (ws.wind_direction2) {
			const char* wc = nullptr;
			if ( wd.wind_direction > 340 || wd.wind_direction <= 20 ) wc = txt_d_northern[gs.language];
			if ( wd.wind_direction > 20 && wd.wind_direction <= 68 ) wc = txt_d_north_eastern[gs.language];
			if ( wd.wind_direction > 68 && wd.wind_direction <=112 ) wc = txt_d_eastern[gs.language];
			if ( wd.wind_direction > 112 && wd.wind_direction <= 158 ) wc = txt_d_south_eastern[gs.language];
			if ( wd.wind_direction > 158 && wd.wind_direction <= 202 ) wc = txt_d_southern[gs.language];
			if ( wd.wind_direction > 202 && wd.wind_direction <= 248 ) wc = txt_d_south_western[gs.language];
			if ( wd.wind_direction > 248 && wd.wind_direction <= 292 ) wc = txt_d_western[gs.language];
			if ( wd.wind_direction > 292 && wd.wind_direction <= 340 ) wc = txt_d_north_western[gs.language];
			pos += sprintf_P(pos, SPACE);
			pos += sprintf_P(pos, wc);
		}
	}
	return a;
}

uint8_t parseWeather(const char* json) {
	LOG(println, json);

	JsonDocument doc;
	DeserializationError error = deserializeJson(doc, json);
	// Test if parsing succeeds.
	if (error) {
		LOG(printf_P, PSTR("deserializeJson() failed: %s\n"), error.c_str());
		return 0;
	}

	const char current[] = "current";
	wd.utc_offset_seconds = doc[F("utc_offset_seconds")]; // относительно GMT
	wd.elevation = doc[F("elevation")]; // высота над уровнем моря
	time_t cur_time = doc[current][F("time")]; // по GMT
	int16_t interval = doc[current][F("interval")];
	wd.temperature = doc[current][F("temperature_2m")];
	wd.apparent_temperature = doc[current][F("apparent_temperature")];
	wd.humidity = doc[current][F("relative_humidity_2m")];
	wd.weather_code = doc[current][F("weather_code")];
	wd.cloud_cover = doc[current][F("cloud_cover")];
	wd.pressure = doc[current][F("surface_pressure")];
	wd.wind_direction = doc[current][F("wind_direction_10m")];
	wd.wind_speed = doc[current][F("wind_speed_10m")];
	wd.wind_gusts = doc[current][F("wind_gusts_10m")];

	// Составление строки с информацией о погоде
	char txt[512];
	messages[MESSAGE_WEATHER].text = String(generate_weather_string(txt));
	messages[MESSAGE_WEATHER].count = ws.weather ? 100: 0;
	messages[MESSAGE_WEATHER].color = ws.color_mode > 0 ? ws.color_mode: ws.color;

	// Синхронизация часового пояса или летнего времени
	if (gs.tz_adjust && wd.utc_offset_seconds != (gs.tz_shift+gs.tz_dst)*3600) {
		LOG(printf_P,PSTR("Timezone not sync: %+i vs %+i in system. "), wd.utc_offset_seconds/3600, gs.tz_shift+gs.tz_dst);
		if (gs.tz_shift*3600 == wd.utc_offset_seconds) {
			gs.tz_dst = 0;
			LOG(println,PSTR("Remove dst time."));
		} else
		if ((gs.tz_shift+1)*3600 == wd.utc_offset_seconds) {
			gs.tz_dst = 1;
			LOG(println,PSTR("Add dst time"));
		} else {
			gs.tz_shift = wd.utc_offset_seconds / 3600;
			gs.tz_dst = 0;
			LOG(printf_P,PSTR("Set system timezone to %+i\n"), wd.utc_offset_seconds/3600);
		}
		save_config_main();
		delay(1);
		syncTime();
	} else
	if (abs(cur_time + wd.utc_offset_seconds - getTimeU()) > (interval + 100)) {
		LOG(printf_P,PSTR("To big time drift (%+li sec.), request time sync.\n"), cur_time - getTimeU());
		syncTime();
	}

	return 1;
}

const char* generate_forecast_string(char* a) {
	char* pos = a;
	pos += sprintf_P(pos, txt_forecast[gs.language]);
	for(uint8_t i=0; i<ws.forecast_days; i++) {
		pos += sprintf_P(pos, SPSTR1, txt_ForecastDay[i][gs.language]);
		if (ws.weather_iconF) {
			pos += sprintf_P(pos, SPSTR1, utf8_to_str(weather_icon_code(fd[i].weather_code)));
		}
		if (ws.weather_codeF) {
			pos += sprintf_P(pos, SPACE);
			pos += sprintf_P(pos, descript_weather_code(fd[i].weather_code), fd[i].weather_code);
		}
		if (ws.temperatureF) {
			pos += sprintf_P(pos, SPACE);
			pos += add_temperature(pos, fd[i].temperature_min, false, false);
			pos += sprintf_P(pos, DOTS);
			pos += add_temperature(pos, fd[i].temperature_max, true, false);
		}
		if (ws.wind_speedF) {
			pos += sprintf_P(pos, SPSTR, txt_wind[gs.language]);
			pos += add_speed(pos, fd[i].wind_speed, false);
			pos += sprintf_P(pos, DOTS);
			pos += add_speed(pos, fd[i].wind_gusts);
		}
		if (ws.wind_directionF) {
			const char* wc = nullptr;
			if( fd[i].wind_direction > 340 || fd[i].wind_direction <= 20 ) wc = txt_d_northern[gs.language];
			if( fd[i].wind_direction > 20 && fd[i].wind_direction <= 68 ) wc = txt_d_north_eastern[gs.language];
			if( fd[i].wind_direction > 68 && fd[i].wind_direction <=112 ) wc = txt_d_eastern[gs.language];
			if( fd[i].wind_direction > 112 && fd[i].wind_direction <= 158 ) wc = txt_d_south_eastern[gs.language];
			if( fd[i].wind_direction > 158 && fd[i].wind_direction <= 202 ) wc = txt_d_southern[gs.language];
			if( fd[i].wind_direction > 202 && fd[i].wind_direction <= 248 ) wc = txt_d_south_western[gs.language];
			if( fd[i].wind_direction > 248 && fd[i].wind_direction <= 292 ) wc = txt_d_western[gs.language];
			if( fd[i].wind_direction > 292 && fd[i].wind_direction <= 340 ) wc = txt_d_north_western[gs.language];
			pos += sprintf_P(pos, SPACE);
			pos += sprintf_P(pos, wc);
		}
		if (i < ws.forecast_days-1) pos += sprintf_P(pos, PSTR(","));
	}
	return a;
}

uint8_t parseForecast(const char* json) {
	LOG(println, json);

	JsonDocument doc;
	DeserializationError error = deserializeJson(doc, json);
	// Test if parsing succeeds.
	if (error) {
		LOG(printf_P, PSTR("deserializeJson() failed: %s\n"), error.c_str());
		return 0;
	}

	const char daily[] = "daily";
	for(uint8_t i=0; i<FORECAST_DAYS; i++) {
		fd[i].weather_code = doc[daily][F("weather_code")][i];
		fd[i].temperature_max = doc[daily][F("temperature_2m_max")][i];
		fd[i].temperature_min = doc[daily][F("temperature_2m_min")][i];
		fd[i].wind_speed = doc[daily][F("wind_speed_10m_max")][i];
		fd[i].wind_gusts = doc[daily][F("wind_gusts_10m_max")][i];
		fd[i].wind_direction = doc[daily][F("wind_direction_10m_dominant")][i];
	}

	char txt[200*FORECAST_DAYS+50];
	messages[MESSAGE_FORECAST].text = String(generate_forecast_string(txt));
	messages[MESSAGE_FORECAST].count = ws.forecast ? 1440: 0;
	messages[MESSAGE_FORECAST].color = ws.color_modeF > 0 ? ws.color_modeF: ws.colorF;

	return 1;
}

int16_t weatherGetElevation() {
	return wd.elevation;
}

float weatherGetTemperature() {
	return wd.temperature;
}

int32_t weatherGetPressure() {
	return lroundf(wd.pressure*100);
}

// https://api.open-meteo.com/v1/forecast?latitude=46.4857&longitude=30.7438&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,cloud_cover,surface_pressure,wind_speed_10m,wind_direction_10m,wind_gusts_10m&wind_speed_unit=ms&timeformat=unixtime&timezone=auto&past_days=1&forecast_days=1

/*
Статусы ответа:
0 - ошибка обработки запроса
1 - успешно
2 - адрес не работает
3 - ошибка сети
*/

uint8_t weatherUpdate(uint8_t wType) {
	if (fl_https_notInit) https_Init();
	// WiFiClient WEB_client;
	// HTTPClient httpReq;

	char LatLong[50];
	sprintf_P(LatLong, PSTR("latitude=%.4f&longitude=%.4f"), gs.latitude, gs.longitude);
	uint8_t status = 1;
	#ifdef USE_HTTPS
	String req = F("https");
	#else
	String req = F("http");
	#endif
	req += F("://api.open-meteo.com/v1/forecast?");
	req += LatLong;
	if( wType == FORECAST )
		req += F("&daily=weather_code,temperature_2m_max,temperature_2m_min,wind_speed_10m_max,wind_gusts_10m_max,wind_direction_10m_dominant&timezone=auto&wind_speed_unit=ms&forecast_days=" ToSTRING(FORECAST_DAYS));
	else
		req += F("&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,cloud_cover,surface_pressure,wind_speed_10m,wind_direction_10m,wind_gusts_10m&wind_speed_unit=ms&timeformat=unixtime&timezone=auto&past_days=0&forecast_days=1");
	LOG(println, req);
	if (httpReq.begin(WEB_P, req)) {
		int httpCode = httpReq.GET();
		LOG(printf_P, PSTR("http answer code: %i, %s\n"), httpCode, httpReq.errorToString(httpCode).c_str());
		if( httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY )
			if( wType == FORECAST )
				status = parseForecast(httpReq.getString().c_str()); // простой прогноз на 3 дня, включая текущий
			else
				status = parseWeather(httpReq.getString().c_str()); //, _httpReq.getSize()); // текущая погода
		else status = 2;
		httpReq.end();
	} else status = 3;
	return status;
}

// Примитивный парсер json и XML
String digJSON(String& str, const char* search, bool json=true) {
	if( strlen(search) == 0 ) return String("");
	int s1, s2, s3;
	s1 = str.indexOf(search);
	if( s1 > 0 ) {
		s2 = str.indexOf(json ? ":\"": ">", s1);
		if( s2 > 0 ) {
			s2 += json ? 2: 1;
			while( (s3 = str.indexOf(json ? "\"": "</", s2)) > 0 ) { 
				if( !json || (json && str[s3-1] != '\\') )
					return StringConverters::jsonDecode(str.substring(s2, s3));
				s2 = s3+1;
			};
		}
	}
	return String("");
}

// обрезание лишних символов
void myTrim(String& str) {
	str.replace("\n", "");
	str.replace("\r", "");
	str.trim();
}

// выделение текста из json/XML
void parseQuote(String txt, bool type=true) {
	String s = digJSON(txt, quote.quote.c_str(), type);
	if( s.length() > 0 ) myTrim(s);
	// messages[MESSAGE_QUOTE].text = F("Цитата: ");
	messages[MESSAGE_QUOTE].text = String(txt_quote[gs.language]);
	messages[MESSAGE_QUOTE].text += s;
	s = digJSON(txt, quote.author.c_str(), type);
	if( s.length() > 1 ) {
		myTrim(s);
		messages[MESSAGE_QUOTE].text += ( s[0] == '-' || s[1] == ' ' ) ? " " + s: " (" + s + ")"; // perl я программист старый просто
	}
	#ifdef DEBUG
	if( messages[MESSAGE_QUOTE].text.length() <= strlen_P(txt_quote[gs.language]) ) // если не нашли цитату в xml
		LOG(printf_P, PSTR("Error parse JSON/XML.\nSource:\n%s\n"), txt.c_str());
	#endif
}

/*
Запрос новой цитаты
0 - ошибка сети
1 - успех
2 - адрес не работает
*/
uint8_t quoteGet() {
	#ifdef DEBUG
	unsigned long start_time = millis();
	#endif
	uint8_t result = 0;
	if (fl_https_notInit) https_Init();
	bool fl_isSecure = quote.url.indexOf("https://") >= 0;

	String req = quote.url; // F("api.forismatic.com/api/1.0/?method=getQuote&format=text&lang=ru");
	String params = quote.params;
	if( params.length() > 0 ) {
		switch (qs.lang) {
			case 1:
				params += F("en");
				break;
			case 2:
				params += F("ru");
				break;
			case 3:
				params += F("uk");
				break;
		}
		if(quote.method == Q_GET) {
			req += "?";
			req += params;
		}
	}

	LOG(println, req);
	if (httpReq.begin(fl_isSecure? WEB_S: WEB_P, req)) {
		int httpCode;
		if(quote.method) {
			httpReq.addHeader("Content-Type", "application/x-www-form-urlencoded");
			httpCode = httpReq.POST(params);
		} else
			httpCode = httpReq.GET();

		LOG(printf_P, PSTR("http answer code: %i, %s\n"), httpCode, httpReq.errorToString(httpCode).c_str());
		if( httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY ) {
			if(quote.type)
				parseQuote(httpReq.getString(), quote.type == Q_JSON);
			else {
				messages[MESSAGE_QUOTE].text = String(txt_quote[gs.language]);
				messages[MESSAGE_QUOTE].text += httpReq.getString();
			}
			messages[MESSAGE_QUOTE].count = qs.enabled ? 100: 0;
			messages[MESSAGE_QUOTE].timer.setInterval(1000U * (qs.period+1));
			messages[MESSAGE_QUOTE].color = qs.color_mode > 0 ? qs.color_mode: qs.color;
			LOG(printf_P, PSTR("Quote: %s\n"), messages[MESSAGE_QUOTE].text.c_str());
			result = 1;
		} else
			result = 2;
		httpReq.end();
	}
	LOG(printf_P, PSTR("request time is: %lu msec\n"), millis()-start_time);
	return result;
}

// Заполнение структуры с параметрами сервера.
void quotePrepare(bool force) {
	if( !quote.fl_init || force ) {
		switch (qs.server) {
			case 1: // ultragenerator.com
				if(random(0,2)) {
					quote.url = F("https://ultragenerator.com/citaty/handler.php");
					quote.type = Q_XML;
					quote.quote = F("quote");
					quote.author = F("author");
				} else {
					quote.url = F("https://ultragenerator.com/facts/handler.php");
					quote.type = Q_JSON;
					quote.quote = F("text");
					quote.author = "";
				}
				quote.params = ""; // у этого сервиса нет параметров. И вообще не факт, что это самостоятельный сервис
				quote.method = Q_GET;
				break;
			case 2: // own server
				quote.url = qs.url;
				quote.params = qs.params;
				quote.method = qs.method;
				quote.type = qs.type;
				quote.quote = qs.quote_field;
				quote.author = qs.author_field;
				break;
			default: // forismatic.com умер, временная заглушка 
				quote.url = F("https://dummyjson.com/quotes/random"); //http://api.forismatic.com/api/1.0/"); forismatic.com умер :(
				quote.params = ""; //F("method=getQuote&format=text&lang=");
				quote.method = Q_GET;
				quote.type = Q_JSON; //Q_TEXT;
				quote.quote = F("quote");
				quote.author = F("author");
				break;
		}
		quote.fl_init = true;
	}
}

uint8_t quoteUpdate() {
	quotePrepare(qs.server == 1);
	return quoteGet();
}

static const uint16_t JAAM_FLAG_AIR_ALERT = 1 << 0;
static const uint16_t JAAM_FLAG_YELLOW = 1 << 11;
static const uint16_t JAAM_FLAG_RED = 1 << 12;
static const uint16_t JAAM_FLAG_KNOWN = 0x1FFF;
static const uint32_t JAAM_EVENT_TIMEOUT = 300000U;

#ifdef ESP32
static WiFiClientSecure jaamTlsClient;
#else
static BearSSL::WiFiClientSecure jaamTlsClient;
#endif
static bool jaamHasState = false;
static bool jaamRestHasState = false;
static bool jaamNeedsStateApply = false;
static bool jaamForceDisplay = false;
static bool jaamForceTelegram = false;
static bool jaamForceSound = false;
static bool jaamNightDisplayActive = false;
static uint16_t jaamHash = 0;
static uint16_t jaamRegionFlags = 0;
static uint16_t jaamParentFlags = 0;
static uint16_t jaamEventFlags = 0;
static uint32_t jaamEventAt = 0;
static uint32_t jaamReconnectAt = 0;
static uint32_t jaamWebQuietUntil = 0;
static uint32_t jaamConnectedAt = 0;
static uint32_t jaamLastPacketAt = 0;
static uint16_t jaamConnectedLocation = 0;
static int16_t jaamCloseReason = -1;
static char jaamLastError[48] = "";

static String aaDisplayText[13];
static uint32_t aaDisplayColor[13];
static uint8_t aaDisplayCount = 0;
static uint8_t aaDisplayIndex = 0;
static uint16_t aaSoundQueue[13];
static uint8_t aaSoundCount = 0;
static uint8_t aaSoundIndex = 0;

// Структура для зберігання стану тривог по регіонам
static struct {
	uint16_t region_id;
	uint16_t flags;
	uint32_t last_update;
} jaamRegionStates[MAX_TRACKED_REGIONS];
static uint8_t jaamRegionStateCount = 0;
static uint32_t jaamLastStateChange = 0;

static String aa_norm(const String& src) {
	String out = src;
	out.trim();
	out.toLowerCase();
	return out;
}

static uint16_t aa_parent_location_id() {
	String region = aas.region;
	region.trim();
	region.replace(F(" область"), F(""));
	region.replace(F(" обл."), F(""));
	region.replace(F("м. "), F(""));
	const JaamRegion* match = jaam_find_region_by_name(region.c_str());
	return match ? pgm_read_word(&match->id) : 0;
}

static uint16_t aa_get_u16(const char* data, size_t offset) {
		return (uint8_t)data[offset] | ((uint16_t)(uint8_t)data[offset + 1] << 8);
}

static int8_t aa_primary_threat(uint16_t flags) {
		static const uint8_t priority[] = {12,11,8,7,6,5,10,1,0,4,3,2,9};
		for (uint8_t bit : priority) {
			if (flags & (1U << bit)) return bit;
		}
		return -1;
}

static String aa_default_threat_text(uint8_t bit) {
		const bool ua = gs.language == 2;
		const bool en = gs.language == 0;
		switch (bit) {
			case 0: return en ? F("Air alert") : ua ? F("Повітряна тривога") : F("Воздушная тревога");
			case 1: return en ? F("Artillery threat") : ua ? F("Артилерійська небезпека") : F("Артиллерийская опасность");
			case 2: return en ? F("Street fighting") : ua ? F("Вуличні бої") : F("Уличные бои");
			case 3: return en ? F("Chemical threat") : ua ? F("Хімічна небезпека") : F("Химическая опасность");
			case 4: return en ? F("Nuclear threat") : ua ? F("Ядерна небезпека") : F("Ядерная опасность");
			case 5: return en ? F("UAV threat") : ua ? F("Загроза БПЛА") : F("Угроза БПЛА");
			case 6: return en ? F("Missile threat") : ua ? F("Ракетна загроза") : F("Ракетная угроза");
			case 7: return en ? F("Aerial bomb threat") : ua ? F("Загроза КАБ") : F("Угроза КАБ");
			case 8: return en ? F("Ballistic threat") : ua ? F("Балістична загроза") : F("Баллистическая угроза");
			case 9: return en ? F("Explosions") : ua ? F("Вибухи") : F("Взрывы");
			case 10: return en ? F("Recon drone") : ua ? F("Розвідувальний дрон") : F("Разведывательный дрон");
			case 11: return en ? F("Yellow alert level") : ua ? F("Жовтий рівень тривоги") : F("Жёлтый уровень тревоги");
			case 12: return en ? F("Red alert level") : ua ? F("Червоний рівень тривоги") : F("Красный уровень тревоги");
		}
		return en ? F("No active threats") : ua ? F("Немає активних загроз") : F("Нет активных угроз");
}

static String aa_default_active_text(uint16_t flags) {
		const int8_t primary = aa_primary_threat(flags);
		if (primary >= 0) return aa_default_threat_text(primary);
		return gs.language == 0 ? F("No active threats") : gs.language == 2 ? F("Немає активних загроз") : F("Нет активных угроз");
}

String airAlertThreatsText(uint16_t flags) {
		String result;
		flags &= JAAM_FLAG_KNOWN;
		for (uint8_t bit = 0; bit < 13; bit++) {
			if (!(flags & (1U << bit))) continue;
			if (result.length()) result += '\n';
			result += aas.threat_text[bit].length()
				? aas.threat_text[bit]
				: aa_default_threat_text(bit);
		}
		return result;
}

static String aa_telegram_threats_text(uint16_t flags) {
		String result;
		static const char* const icons[13] = {
			"", "", "", "", "", "🛸 ", "🚀 ", "✈️ ", "",
			"💥 ", "", "🟡 ", "🔴 "
		};

		flags &= JAAM_FLAG_KNOWN;
		for (uint8_t bit = 0; bit < 13; bit++) {
			if (!(flags & (1U << bit))) continue;
			if (result.length()) result += '\n';
			result += icons[bit];
			result += aas.threat_text[bit].length()
				? aas.threat_text[bit]
				: aa_default_threat_text(bit);
		}
		return result;
}

static void aa_play_melody_number(uint16_t melody) {
		if (!melody || !(fl_run_allow || aas.melodies_at_night)) return;
		mp3_reread();
		mp3_update();
		mp3_disableLoopAll();
		mp3_disableLoop();
		mp3_volume(aas.volume);
		if (mp3_all > 0) mp3_play(constrain((int)melody, 1, mp3_all));
}

static uint8_t aa_level_bit(uint16_t flags) {
		return (flags & JAAM_FLAG_RED) ? 12 : (flags & JAAM_FLAG_YELLOW) ? 11 : 0;
}

static const uint8_t aaThreatPriority[] = {8,7,6,5,10,1,4,3,2,9};

static void aa_add_display_item(uint8_t bit) {
		if (aaDisplayCount >= 13) return;
		aaDisplayText[aaDisplayCount] = aas.threat_text[bit].length()
			? aas.threat_text[bit]
			: aa_default_threat_text(bit);
		aaDisplayColor[aaDisplayCount] = aas.threat_color[bit];
		aaDisplayCount++;
}

static void aa_prepare_display_queue(uint16_t flags, bool active, bool dismissAlert, bool forceDisplay) {
		aaDisplayCount = 0;
		aaDisplayIndex = 0;
		temp_text& msg = messages[MESSAGE_AIRALERT];

		if (!active) {
			if (dismissAlert || forceDisplay) {
				aaDisplayText[aaDisplayCount] = forceDisplay && !dismissAlert
					? txt_alert_no[gs.language]
					: (aas.text_off.length() > 0
						? aas.text_off
						: txt_alert_dismiss[gs.language]);
				aaDisplayColor[aaDisplayCount] =
					aas.color_mode_off > 0 ? aas.color_mode_off : aas.color_off;
				aaDisplayCount++;
			}
		} else {
			const uint8_t levelBit = aa_level_bit(flags);
			if (levelBit) aa_add_display_item(levelBit);

			bool hasConcreteThreat = false;
			for (uint8_t bit : aaThreatPriority) {
				if (flags & (1U << bit)) {
					aa_add_display_item(bit);
					hasConcreteThreat = true;
				}
			}
			// The generic air-alert flag is only useful when no detailed threat was received.
			if (!hasConcreteThreat && (flags & JAAM_FLAG_AIR_ALERT)) aa_add_display_item(0);

			if (!aaDisplayCount) {
				aaDisplayText[aaDisplayCount] = aas.text_on.length() > 0
					? aas.text_on
					: aa_default_active_text(flags);
				aaDisplayColor[aaDisplayCount] =
					aas.alert_level == 2 ? aas.color_red : aas.color_yellow;
				aaDisplayCount++;
			}
		}

		msg.count = aaDisplayCount;
		msg.timer.setInterval(5000);
		msg.timer.setNext(1);
		if (!aaDisplayCount) {
			msg.text = "";
			aaDisplayIndex = 0;
		}
}

void airAlertPrepareNextDisplay() {
		if (aaDisplayIndex >= aaDisplayCount) return;
		temp_text& msg = messages[MESSAGE_AIRALERT];
		msg.text = aaDisplayText[aaDisplayIndex];
		msg.color = aaDisplayColor[aaDisplayIndex++];
}

static void aa_queue_sounds(uint16_t flags, bool dismissAlert) {
		aaSoundCount = 0;
		aaSoundIndex = 0;
		if (dismissAlert) {
			if (aas.melody_off) aaSoundQueue[aaSoundCount++] = aas.melody_off;
			return;
		}

		const uint8_t levelBit = aa_level_bit(flags);
		if (levelBit && (aas.threat_melody[levelBit] || aas.melody_on)) {
			aaSoundQueue[aaSoundCount++] =
				aas.threat_melody[levelBit] ? aas.threat_melody[levelBit] : aas.melody_on;
		}
		for (uint8_t bit : aaThreatPriority) {
			if (!(flags & (1U << bit))) continue;
			const uint16_t melody = aas.threat_melody[bit] ? aas.threat_melody[bit] : aas.melody_on;
			if (melody && aaSoundCount < 13) aaSoundQueue[aaSoundCount++] = melody;
		}
		if (!aaSoundCount && (flags & JAAM_FLAG_AIR_ALERT)) {
			const uint16_t melody = aas.threat_melody[0] ? aas.threat_melody[0] : aas.melody_on;
			if (melody) aaSoundQueue[aaSoundCount++] = melody;
		}
}

void airAlertSoundLoop() {
		if (aaSoundIndex >= aaSoundCount || mp3_playNow) return;
		aa_play_melody_number(aaSoundQueue[aaSoundIndex++]);
}

static void aa_apply_flags(uint16_t flags, bool forceDisplay, bool forceTelegram = false, bool forceSound = false) {
		flags &= JAAM_FLAG_KNOWN;
		for (uint8_t i = 0; i < 13; i++) {
			if (!aas.threat_enabled[i]) flags &= ~(1U << i);
		}
		const bool active = flags != 0;
		const uint8_t oldState = aas.state;
		const uint8_t oldLevel = aas.alert_level;
		const uint16_t oldFlags = aas.threat_flags;
		const uint8_t level = (flags & JAAM_FLAG_RED) ? 2 : active ? 1 : 0;
		const bool dismissAlert = oldState && !active;

		aas.state = active;
		aas.alert_level = level;
		aas.threat_flags = flags;
		const bool changed = oldFlags != flags ||
				oldState != aas.state || oldLevel != aas.alert_level;
		if (!changed && !forceDisplay && !forceTelegram && !forceSound) return;
		save_config_security();

		temp_text& msg = messages[MESSAGE_AIRALERT];
		if (!forceDisplay && !fl_run_allow && !aas.messages_at_night) {
			msg.count = 0;
		} else {
			aa_prepare_display_queue(flags, active, dismissAlert, forceDisplay);
			messages[MESSAGE_WEB].count = 0;
			messages[MESSAGE_WEATHER].count = 0;
			messages[MESSAGE_QUOTE].count = 0;
			messages[MESSAGE_FORECAST].count = 0;
			if (!forceDisplay && !fl_run_allow && aas.messages_at_night) {
				jaamNightDisplayActive = aaDisplayCount > 0;
			}
		}
		
		// Відправка в Telegram - при forceTelegram відправляємо ВСІ типи загроз
		// При звичайному оновленні - тільки нові, але обов'язково при скасуванні тривоги
		const uint16_t addedFlags = flags & ~oldFlags;
		const uint16_t newFlags = forceTelegram ? flags : addedFlags;
		if (aas.telegram_messages &&
			(newFlags || oldState != aas.state || forceTelegram || dismissAlert)) {
			String tgMessage;
			if (active) {
				tgMessage = "🚨 Повітряна тривога!\n";
				// Якщо forceTelegram - показуємо ВСІ типи, інакше тільки нові
				String threats = forceTelegram
					? aa_telegram_threats_text(flags)
					: aa_telegram_threats_text(newFlags);
				tgMessage += threats.length()
					? threats
					: (aas.text_on.length() ? aas.text_on : aa_default_active_text(flags));
			} else if (dismissAlert) {
				// При отбое тревоги - показываем сообщение об отбое
				tgMessage = "✅ ";
				tgMessage += aas.text_off.length() > 0
					? aas.text_off
					: txt_alert_dismiss[gs.language];
			} else {
				tgMessage = "";
			}
			if (tgMessage.length() > 0) {
				tb_send_msg(tgMessage);
			}
		}
		if ((changed || forceSound || dismissAlert) && !forceDisplay) {
			aa_queue_sounds(forceSound ? flags : (dismissAlert ? 0 : addedFlags), dismissAlert);
			airAlertSoundLoop();
		}
}

void airAlertNotifyCurrent() {
		if (!aas.state) return;
		jaamForceTelegram = true;
		jaamForceDisplay = true;
		jaamNeedsStateApply = true;
}

bool airAlertNightDisplayActive() {
		if (screenIsFree) jaamNightDisplayActive = false;
		return jaamNightDisplayActive;
}

static void aa_ensure_client_id() {
		bool valid = aas.client_id.length() == 36;
		for (uint8_t i = 0; valid && i < 36; i++) {
			const char c = aas.client_id.charAt(i);
			const bool separator = i == 8 || i == 13 || i == 18 || i == 23;
			const bool hex = (c >= '0' && c <= '9') ||
				(c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
			if ((separator && c != '-') || (!separator && !hex)) valid = false;
		}
		if (valid) return;
		char id[49];
		const uint16_t a = random(0x10000);
		const uint16_t b = random(0x10000);
		const uint16_t c = random(0x10000);
		const uint16_t d = random(0x1000);
		const uint16_t e = 0x8000 | random(0x4000);
		const uint16_t f = random(0x10000);
		const uint16_t g = random(0x10000);
		const uint16_t h = random(0x10000);
		snprintf(id, sizeof(id), "%04x%04x-%04x-4%03x-%04x-%04x%04x%04x",
			(unsigned int)a, (unsigned int)b, (unsigned int)c, (unsigned int)d,
			(unsigned int)e, (unsigned int)f, (unsigned int)g, (unsigned int)h);
		aas.client_id = id;
		save_config_security();
}

static void aa_handle_jaam_message(const char* data, size_t length) {
		jaamLastPacketAt = millis();
		if (length < 1) return;
		const uint8_t type = (uint8_t)data[0];

		if (type == 0xA1) {
			if (length < 5 || (length - 5) % 4) return;
			const uint16_t actualHash = aa_get_u16(data, 1);
			const uint16_t previousHash = aa_get_u16(data, 3);
			const bool fullState = !jaamHasState;
			if (jaamHasState && previousHash != jaamHash) {
				LOG(println, PSTR("JAAM WebSocket hash mismatch, reconnecting"));
				jaamTlsClient.stop();
				jaamReconnectAt = millis() + 5000U;
				return;
			}
		
			// Only the first 0xA1 packet is a full snapshot. Later packets
			// contain changed regions, so absent regions keep their state.
			if (fullState) {
				airAlertRegionStateClear();
				jaamRegionFlags = 0;
				jaamParentFlags = 0;
			}
			const uint16_t parentId = aa_parent_location_id();

			for (size_t offset = 5; offset + 4 <= length; offset += 4) {
				const uint16_t region_id = aa_get_u16(data, offset);
				const uint16_t flags = aa_get_u16(data, offset + 2);
			
				// Зберігаємо дані про ВСІ регіони
				airAlertRegionStateAdd(region_id, flags);
			
				// Порівнюємо з поточним регіоном
				if (region_id == aas.location_id) {
					jaamRegionFlags = flags;
				} else if (parentId && region_id == parentId) {
					jaamParentFlags = flags;
				}
			}
			jaamHash = actualHash;
			jaamHasState = true;
			jaamRestHasState = false;
			jaamNeedsStateApply = true;
		} else if (type == 0xA2 && (length - 1) % 4 == 0) {
			const uint16_t parentId = aa_parent_location_id();
			uint16_t relevantEventFlags = 0;
			bool foundRelevantEvent = false;
			for (size_t offset = 1; offset + 4 <= length; offset += 4) {
				const uint16_t regionId = aa_get_u16(data, offset);
				if (regionId != aas.location_id && (!parentId || regionId != parentId)) continue;
				relevantEventFlags |= aa_get_u16(data, offset + 2);
				foundRelevantEvent = true;
			}
			if (foundRelevantEvent) {
				const bool eventChanged = relevantEventFlags != jaamEventFlags;
				jaamEventFlags = relevantEventFlags;
				jaamEventAt = millis();
				if (eventChanged) {
					jaamForceTelegram = true;
					jaamForceSound = true;
					jaamNeedsStateApply = true;
				}
			}
		}
}

static bool aa_jaam_send_frame(uint8_t opcode, const uint8_t* payload, size_t length) {
		if (!jaamTlsClient.connected()) return false;
		if (length > 512) return false;
		uint8_t mask[4] = {
			(uint8_t)random(256), (uint8_t)random(256),
			(uint8_t)random(256), (uint8_t)random(256)
		};
		uint8_t frame[520];
		size_t frameLength = 0;
		frame[frameLength++] = 0x80 | opcode;
		if (length < 126) {
			frame[frameLength++] = 0x80 | (uint8_t)length;
		} else {
			frame[frameLength++] = 0x80 | 126;
			frame[frameLength++] = (uint8_t)(length >> 8);
			frame[frameLength++] = (uint8_t)length;
		}
		memcpy(frame + frameLength, mask, sizeof(mask));
		frameLength += sizeof(mask);
		for (size_t i = 0; i < length; i++) {
			frame[frameLength++] = payload[i] ^ mask[i & 3];
		}
		return jaamTlsClient.write(frame, frameLength) == frameLength;
}

static bool aa_jaam_connect() {
		#ifdef ESP8266
		jaamTlsClient.setBufferSizes(1536, 256);
		#endif
		jaamTlsClient.setInsecure();
		jaamTlsClient.setTimeout(5);
		jaamTlsClient.stop();
		if (!jaamTlsClient.connect("ws.jaam.net.ua", 443)) {
			snprintf(jaamLastError, sizeof(jaamLastError), "TLS connect failed");
			return false;
		}

		uint8_t keyBytes[16];
		for (uint8_t i = 0; i < sizeof(keyBytes); i++) keyBytes[i] = random(256);
		#ifdef ESP8266
		String key = base64::encode(keyBytes, sizeof(keyBytes), false);
		#else
		String key = base64::encode(keyBytes, sizeof(keyBytes));
		#endif
		jaamTlsClient.print(F("GET /data_service_v1 HTTP/1.1\r\n"));
		jaamTlsClient.print(F("Host: ws.jaam.net.ua\r\n"));
		jaamTlsClient.print(F("Upgrade: websocket\r\n"));
		jaamTlsClient.print(F("Connection: Upgrade\r\n"));
		jaamTlsClient.print(F("Sec-WebSocket-Key: "));
		jaamTlsClient.print(key);
		jaamTlsClient.print(F("\r\nSec-WebSocket-Version: 13\r\n\r\n"));

		String status = jaamTlsClient.readStringUntil('\n');
		status.trim();
		bool upgraded = status.indexOf(F(" 101 ")) >= 0;
		while (jaamTlsClient.connected()) {
			String line = jaamTlsClient.readStringUntil('\n');
			line.trim();
			if (!line.length()) break;
		}
		if (!upgraded) {
			snprintf(jaamLastError, sizeof(jaamLastError), "HTTP %s", status.c_str());
			jaamTlsClient.stop();
			return false;
		}
		jaamConnectedAt = millis();
		jaamLastPacketAt = 0;
		jaamConnectedLocation = aas.location_id;
		jaamHasState = false;
		jaamParentFlags = 0;
		jaamHash = 0;
		jaamCloseReason = -1;
		jaamLastError[0] = '\0';
		airAlertRegionStateInit();
		return true;
}

static bool aa_jaam_send_hello() {
		String hello = F("hello:{\"service_id\":\"clock-ws2812b-alarm\",\"client_id\":\"");
		hello += aas.client_id;
		hello += F("\",\"name\":\"Clock WS2812B Alarm\",\"website\":\"https://github.com/SerhiiLe/clock-ws2812b\",\"contact\":\"slebedenko@gmail.com\",\"version\":\"2.6.1-jaam2\"}");
		return aa_jaam_send_frame(1, (const uint8_t*)hello.c_str(), hello.length());
}

static void aa_jaam_poll() {
		while (jaamTlsClient.connected() && jaamTlsClient.available() >= 2) {
			const uint8_t first = jaamTlsClient.read();
			const uint8_t second = jaamTlsClient.read();
			size_t length = second & 0x7F;
			if (length == 126) {
				length = ((size_t)jaamTlsClient.read() << 8) | jaamTlsClient.read();
			} else if (length == 127) {
				for (uint8_t i = 0; i < 8; i++) jaamTlsClient.read();
				jaamTlsClient.stop();
				return;
			}
			if (length > 512) {
				jaamTlsClient.stop();
				return;
			}
			uint8_t payload[512];
			uint8_t mask[4] = {0};
			if (second & 0x80) jaamTlsClient.readBytes(mask, sizeof(mask));
			const size_t received = jaamTlsClient.readBytes(payload, length);
			if (received != length) break;
			for (size_t i = 0; i < length; i++) payload[i] ^= mask[i & 3];
			const uint8_t opcode = first & 0x0F;
			if (opcode == 2) {
				aa_handle_jaam_message((const char*)payload, length);
			} else if (opcode == 8) {
				jaamCloseReason = length >= 2 ? ((int16_t)payload[0] << 8 | payload[1]) : 1000;
				const size_t reasonLength = length > 2 ? min((size_t)(length - 2), (size_t)(sizeof(jaamLastError) - 1)) : 0;
				if (reasonLength) {
					memcpy(jaamLastError, payload + 2, reasonLength);
					jaamLastError[reasonLength] = '\0';
				} else {
					snprintf(jaamLastError, sizeof(jaamLastError), "close %d", jaamCloseReason);
				}
				jaamTlsClient.stop();
				jaamHasState = false;
				jaamReconnectAt = millis() + 30000U;
			} else if (opcode == 9) {
				aa_jaam_send_frame(10, payload, length);
			}
		}
}

bool airAlertWebsocketConnected() {
		return jaamTlsClient.connected();
}

bool airAlertWebsocketHasState() {
		return jaamHasState;
}

bool airAlertHasState() {
		return jaamHasState || jaamRestHasState;
}

uint16_t airAlertCurrentFlags() {
		return aas.threat_flags & JAAM_FLAG_KNOWN;
}

const char* airAlertSource() {
		return airAlertWebsocketConnected() ? "JAAM WebSocket" : "JAAM REST";
}

int16_t airAlertWebsocketCloseReason() {
		return jaamCloseReason;
}

const char* airAlertWebsocketLastError() {
		return jaamLastError;
}

void airAlertReapplySettings() {
		jaamNeedsStateApply = airAlertWebsocketHasState();
}

void airAlertWebActivity() {
		jaamWebQuietUntil = millis() + 10000U;
}

void airAlertWebsocketLoop(bool forceDisplay) {
		if (!aas.enable) return;
		aa_ensure_client_id();
		jaamForceDisplay = jaamForceDisplay || forceDisplay;

		if (aas.location_id == 0) return;
		if (jaamConnectedLocation && jaamConnectedLocation != aas.location_id) {
			jaamTlsClient.stop();
			jaamHasState = false;
			jaamRegionFlags = 0;
			jaamParentFlags = 0;
			jaamEventFlags = 0;
			jaamForceSound = false;
			jaamConnectedLocation = 0;
			airAlertRegionStateClear();
		}

		if (!airAlertWebsocketConnected() && millis() >= jaamReconnectAt && millis() >= jaamWebQuietUntil) {
			LOG(println, PSTR("Connecting to JAAM WebSocket"));
			if (aa_jaam_connect() && aa_jaam_send_hello()) {
				jaamLastPacketAt = millis();
			} else {
				jaamTlsClient.stop();
				if (!jaamLastError[0]) snprintf(jaamLastError, sizeof(jaamLastError), "hello failed");
				jaamReconnectAt = millis() + 30000U;
			}
		}
		if (airAlertWebsocketConnected()) aa_jaam_poll();
		if (airAlertWebsocketConnected() && !jaamHasState && jaamConnectedAt &&
			millis() - jaamConnectedAt >= 30000U) {
			LOG(println, PSTR("JAAM WebSocket sent no initial state, reconnecting"));
			jaamTlsClient.stop();
			jaamReconnectAt = millis() + 30000U;
		}
		if (airAlertWebsocketConnected() && jaamLastPacketAt &&
			millis() - jaamLastPacketAt >= 180000U) {
			LOG(println, PSTR("JAAM WebSocket is stale, reconnecting"));
			jaamTlsClient.stop();
			jaamReconnectAt = millis() + 30000U;
		}

		if (jaamEventFlags && millis() - jaamEventAt >= JAAM_EVENT_TIMEOUT) {
			jaamEventFlags = 0;
			jaamNeedsStateApply = true;
		}
		if (jaamNeedsStateApply) {
			const uint16_t flags = airAlertWebsocketHasState() || jaamEventFlags
				? jaamRegionFlags | jaamParentFlags | jaamEventFlags
				: aas.threat_flags;
			const bool displayNow = jaamForceDisplay && screenIsFree;
			aa_apply_flags(flags, displayNow, jaamForceTelegram, jaamForceSound);
			jaamForceTelegram = false;
			jaamForceSound = false;
			jaamNeedsStateApply = jaamForceDisplay && !displayNow;
			if (displayNow) jaamForceDisplay = false;
		}
}

// REST v2 is used only while the long-lived WebSocket has no initial state.
// This endpoint provides oblast-wide alerts but cannot provide district flags or levels.
uint8_t airAlertUpdate(bool forceDisplay) {
		if (!aas.enable) return 1;
		if (airAlertWebsocketHasState()) return 1;

		if (fl_https_notInit) https_Init();
		String req = F("https://jaam.net.ua/alerts_statuses_v2.json");
		LOG(println, req);
		if (!httpReq.begin(WEB_S, req)) return 3;
		httpReq.setTimeout(9000);
		#if defined(ESP32) || defined(ESP8266)
		httpReq.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
		#endif
		httpReq.setUserAgent(F("ClockWS2812B/2.6.1-jaam2"));
		httpReq.addHeader(F("Accept"), F("application/json"));
		int httpCode = httpReq.GET();
		LOG(printf_P, PSTR("http answer code: %i, %s\n"), httpCode, httpReq.errorToString(httpCode).c_str());
		if (httpCode == HTTP_CODE_TOO_MANY_REQUESTS) {
			httpReq.end();
			return 4;
		}
		if (httpCode != HTTP_CODE_OK) {
			httpReq.end();
			return 2;
		}

		String payload = httpReq.getString();
		httpReq.end();
		if (!payload.length()) return 0;
		JsonDocument doc;
		DeserializationError error = deserializeJson(doc, payload);
		if (error) return 0;
		JsonObject states = doc[F("states")];
		if (states.isNull() || !aas.region.length()) return 0;
		bool matched = false;
		bool active = false;
		bool districtOnly = false;
		for (JsonPair kv : states) {
			if (aa_norm(aas.region) != aa_norm(kv.key().c_str())) continue;
			active = kv.value()[F("alertnow")] | false;
			districtOnly = kv.value()[F("district")] | false;
			matched = true;
			break;
		}
		if (!matched) return 0;
		// If an oblast alert is partial, REST cannot identify the affected
		// district. Keep waiting for the precise WebSocket state instead.
		if (active && districtOnly && (aas.district.length() || aas.city.length())) {
			jaamRestHasState = false;
			return 3;
		}
		aa_apply_flags(active ? JAAM_FLAG_AIR_ALERT : 0, forceDisplay, true, true);
		jaamRestHasState = true;
		return 1;
}

// ===== Функції для управління регіональними тривогами =====

void airAlertRegionStateInit() {
	jaamRegionStateCount = 0;
	jaamLastStateChange = millis();
	memset(jaamRegionStates, 0, sizeof(jaamRegionStates));
}

void airAlertRegionStateAdd(uint16_t region_id, uint16_t flags) {
	for (uint8_t i = 0; i < jaamRegionStateCount; i++) {
		if (jaamRegionStates[i].region_id == region_id) {
			if (flags == 0) {
				jaamRegionStateCount--;
				for (uint8_t j = i; j < jaamRegionStateCount; j++) {
					jaamRegionStates[j] = jaamRegionStates[j + 1];
				}
				memset(&jaamRegionStates[jaamRegionStateCount], 0, sizeof(jaamRegionStates[0]));
				jaamLastStateChange = millis();
				return;
			}
			if (jaamRegionStates[i].flags != flags) {
				jaamRegionStates[i].flags = flags;
				jaamRegionStates[i].last_update = millis();
				jaamLastStateChange = millis();
			}
			return;
		}
	}

	if (flags == 0 || jaamRegionStateCount >= MAX_TRACKED_REGIONS) return;

	// Додаємо новий регіон
	jaamRegionStates[jaamRegionStateCount].region_id = region_id;
	jaamRegionStates[jaamRegionStateCount].flags = flags;
	jaamRegionStates[jaamRegionStateCount].last_update = millis();
	jaamRegionStateCount++;
	jaamLastStateChange = millis();
}

void airAlertRegionStateClear() {
	jaamRegionStateCount = 0;
	memset(jaamRegionStates, 0, sizeof(jaamRegionStates));
	jaamLastStateChange = millis();
}

bool airAlertRegionStateChanged(uint16_t region_id) {
	for (uint8_t i = 0; i < jaamRegionStateCount; i++) {
		if (jaamRegionStates[i].region_id == region_id) {
			return (millis() - jaamRegionStates[i].last_update) < 10000;
		}
	}
	return false;
}

uint16_t airAlertRegionStateGetFlags(uint16_t region_id) {
	for (uint8_t i = 0; i < jaamRegionStateCount; i++) {
		if (jaamRegionStates[i].region_id == region_id) {
			return jaamRegionStates[i].flags;
		}
	}
	return 0;
}

uint8_t airAlertRegionStateGetCount() {
	return jaamRegionStateCount;
}

uint8_t airAlertRegionStateGetLevel(uint16_t region_id) {
	const uint16_t flags = airAlertRegionStateGetFlags(region_id);
	return (flags & (1 << 12)) ? 2 : (flags != 0) ? 1 : 0;
}

uint16_t airAlertRegionStateGetAllFlags(uint8_t index) {
	if (index >= jaamRegionStateCount) return 0;
	return jaamRegionStates[index].flags;
}

uint16_t airAlertRegionStateGetAllId(uint8_t index) {
	if (index >= jaamRegionStateCount) return 0;
	return jaamRegionStates[index].region_id;
}

// Air Alert Levels translations (Переводы уровней тревоги)
const char PROGMEM T_alert_no_en[] = "No alert";
const char PROGMEM T_alert_no_ru[] = "Нет тревоги";
const char PROGMEM T_alert_no_ua[] = "Немає тривоги";
const char* PROGMEM txt_alert_no[LANGUAGES] = {T_alert_no_en, T_alert_no_ru, T_alert_no_ua};

const char PROGMEM T_alert_dismiss_en[] = "Alert dismissed";
const char PROGMEM T_alert_dismiss_ru[] = "Отбой тревоги";
const char PROGMEM T_alert_dismiss_ua[] = "Відбій тривоги";
const char* PROGMEM txt_alert_dismiss[LANGUAGES] = {T_alert_dismiss_en, T_alert_dismiss_ru, T_alert_dismiss_ua};

const char PROGMEM T_alert_yellow_en[] = "Yellow alert";
const char PROGMEM T_alert_yellow_ru[] = "Жёлтая тревога";
const char PROGMEM T_alert_yellow_ua[] = "Жовта тривога";
const char* PROGMEM txt_alert_yellow[LANGUAGES] = {T_alert_yellow_en, T_alert_yellow_ru, T_alert_yellow_ua};

const char PROGMEM T_alert_red_en[] = "Red alert";
const char PROGMEM T_alert_red_ru[] = "Красная тревога";
const char PROGMEM T_alert_red_ua[] = "Червона тривога";
const char* PROGMEM txt_alert_red[LANGUAGES] = {T_alert_red_en, T_alert_red_ru, T_alert_red_ua};

const char PROGMEM T_alert_level_en[] = "Alert level:";
const char PROGMEM T_alert_level_ru[] = "Уровень тревоги:";
const char PROGMEM T_alert_level_ua[] = "Рівень тривоги:";
const char* PROGMEM txt_alert_level[LANGUAGES] = {T_alert_level_en, T_alert_level_ru, T_alert_level_ua};

const char PROGMEM T_region_en[] = "Region:";
const char PROGMEM T_region_ru[] = "Регион:";
const char PROGMEM T_region_ua[] = "Регіон:";
const char* PROGMEM txt_region[LANGUAGES] = {T_region_en, T_region_ru, T_region_ua};
