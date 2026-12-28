// файл с переводами строк на разные языки
#ifndef WEBCLIENT_TRANSLATIONS_H
#define WEBCLIENT_TRANSLATIONS_H

// webClient.cpp

#include "webClient.h"

// переводим в строку, чтобы можно было использовать в запросах
// https://api.open-meteo.com/v1/forecast?latitude=46.4857&longitude=30.7438&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,cloud_cover,surface_pressure,wind_speed_10m,wind_direction_10m,wind_gusts_10m&wind_speed_unit=ms&timeformat=unixtime&timezone=auto&past_days=1&forecast_days=1
#define ToSTRING_(x) #x
#define ToSTRING(x) ToSTRING_(x)

// Описание погоды

/*
WMO Weather interpretation codes (WW)
Code	Description
0	Clear sky
1, 2, 3	Mainly clear, partly cloudy, and overcast
45, 48	Fog and depositing rime fog
51, 53, 55	Drizzle: Light, moderate, and dense intensity
56, 57	Freezing Drizzle: Light and dense intensity
61, 63, 65	Rain: Slight, moderate and heavy intensity
66, 67	Freezing Rain: Light and heavy intensity
71, 73, 75	Snow fall: Slight, moderate, and heavy intensity
77	Snow grains
80, 81, 82	Rain showers: Slight, moderate, and violent
85, 86	Snow showers slight and heavy
95 *	Thunderstorm: Slight or moderate
96, 99 *	Thunderstorm with slight and heavy hail
*/

// переводил как смог, ногами не бить!

static const char PROGMEM T_weather_en[] = "Weather:";
static const char PROGMEM T_weather_ru[] = "Погода:";
static const char* PROGMEM txt_weather[LANGUAGES] = {T_weather_en, T_weather_ru, T_weather_ru};

static const char PROGMEM T_w0_en[] = "Clear sky";
static const char PROGMEM T_w0_ru[] = "Ясно";
static const char* PROGMEM txt_w0[LANGUAGES] = {T_w0_en, T_w0_ru, T_w0_ru};

static const char PROGMEM T_w1_en[] = "Mainly clear";
static const char PROGMEM T_w1_ru[] = "Почти ясно";
static const char PROGMEM T_w1_ua[] = "Переважно ясно";
static const char* PROGMEM txt_w1[LANGUAGES] = {T_w1_en, T_w1_ru, T_w1_ua};

static const char PROGMEM T_w2_en[] = "Partly cloudy";
static const char PROGMEM T_w2_ru[] = "Переменная облачность";
static const char PROGMEM T_w2_ua[] = "Мінлива хмарність";
static const char* PROGMEM txt_w2[LANGUAGES] = {T_w2_en, T_w2_ru, T_w2_ua};

static const char PROGMEM T_w3_en[] = "Overcast";
static const char PROGMEM T_w3_ru[] = "Облачно";
static const char PROGMEM T_w3_ua[] = "Хмарно";
static const char* PROGMEM txt_w3[LANGUAGES] = {T_w3_en, T_w3_ru, T_w3_ua};

static const char PROGMEM T_w45_en[] = "Fog";
static const char PROGMEM T_w45_ru[] = "Туман";
static const char* PROGMEM txt_w45[LANGUAGES] = {T_w45_en, T_w45_ru, T_w45_ru};

static const char PROGMEM T_w48_en[] = "Depositing rime fog";
static const char PROGMEM T_w48_ru[] = "Оседающий туман";
static const char PROGMEM T_w48_ua[] = "Невеликий туман";
static const char* PROGMEM txt_w48[LANGUAGES] = {T_w48_en, T_w48_ru, T_w48_ua};

static const char PROGMEM T_w51_en[] = "Light drizzle";
static const char PROGMEM T_w51_ru[] = "Мряка";
static const char PROGMEM T_w51_ua[] = "Морок";
static const char* PROGMEM txt_w51[LANGUAGES] = {T_w51_en, T_w51_ru, T_w51_ua};

static const char PROGMEM T_w53_en[] = "Drizzle";
static const char PROGMEM T_w53_ru[] = "Лёгкая морось";
static const char PROGMEM T_w53_ua[] = "Легка мряка";
static const char* PROGMEM txt_w53[LANGUAGES] = {T_w53_en, T_w53_ru, T_w53_ua};

static const char PROGMEM T_w55_en[] = "Dense drizzle";
static const char PROGMEM T_w55_ru[] = "Морось";
static const char PROGMEM T_w55_ua[] = "Мряка";
static const char* PROGMEM txt_w55[LANGUAGES] = {T_w55_en, T_w55_ru, T_w55_ua};

static const char PROGMEM T_w56_en[] = "Freezing drizzle";
static const char PROGMEM T_w56_ru[] = "Оседающий иней";
static const char PROGMEM T_w56_ua[] = "Невеликий іній";
static const char* PROGMEM txt_w56[LANGUAGES] = {T_w56_en, T_w56_ru, T_w56_ua};

static const char PROGMEM T_w57_en[] = "Heavy freezing drizzle";
static const char PROGMEM T_w57_ru[] = "Сильный иней";
static const char PROGMEM T_w57_ua[] = "Сильний іній";
static const char* PROGMEM txt_w57[LANGUAGES] = {T_w57_en, T_w57_ru, T_w57_ua};

static const char PROGMEM T_w61_en[] = "Slight rain";
static const char PROGMEM T_w61_ru[] = "Небольшой дождь";
static const char PROGMEM T_w61_ua[] = "Невеликий дощ";
static const char* PROGMEM txt_w61[LANGUAGES] = {T_w61_en, T_w61_ru, T_w61_ua};

static const char PROGMEM T_w63_en[] = "Rain";
static const char PROGMEM T_w63_ru[] = "Дождь";
static const char PROGMEM T_w63_ua[] = "Дощ";
static const char* PROGMEM txt_w63[LANGUAGES] = {T_w63_en, T_w63_ru, T_w63_ua};

static const char PROGMEM T_w65_en[] = "Heavy rain";
static const char PROGMEM T_w65_ru[] = "Сильный дождь";
static const char PROGMEM T_w65_ua[] = "Сильний дощ";
static const char* PROGMEM txt_w65[LANGUAGES] = {T_w65_en, T_w65_ru, T_w65_ua};

static const char PROGMEM T_w66_en[] = "Freezing rain";
static const char PROGMEM T_w66_ru[] = "Небольшое оледенение";
static const char PROGMEM T_w66_ua[] = "Невелика ожеледиця";
static const char* PROGMEM txt_w66[LANGUAGES] = {T_w66_en, T_w66_ru, T_w66_ua};

static const char PROGMEM T_w67_en[] = "Heavy freezing rain";
static const char PROGMEM T_w67_ru[] = "Оледенение";
static const char PROGMEM T_w67_ua[] = "Ожеледиця";
static const char* PROGMEM txt_w67[LANGUAGES] = {T_w67_en, T_w67_ru, T_w67_ua};

static const char PROGMEM T_w71_en[] = "Snow fall";
static const char PROGMEM T_w71_ru[] = "Небольшой снег";
static const char PROGMEM T_w71_ua[] = "Невеликий сніг";
static const char* PROGMEM txt_w71[LANGUAGES] = {T_w71_en, T_w71_ru, T_w71_ua};

static const char PROGMEM T_w73_en[] = "Moderate snow fall";
static const char PROGMEM T_w73_ru[] = "Снег";
static const char PROGMEM T_w73_ua[] = "Сніг";
static const char* PROGMEM txt_w73[LANGUAGES] = {T_w73_en, T_w73_ru, T_w73_ua};

static const char PROGMEM T_w75_en[] = "Heavy snow fall";
static const char PROGMEM T_w75_ru[] = "Сильный снег";
static const char PROGMEM T_w75_ua[] = "Сильний сніг";
static const char* PROGMEM txt_w75[LANGUAGES] = {T_w75_en, T_w75_ru, T_w75_ua};

static const char PROGMEM T_w77_en[] = "Snow grains";
static const char PROGMEM T_w77_ru[] = "Снежная крупа";
static const char PROGMEM T_w77_ua[] = "Сніжна крупа";
static const char* PROGMEM txt_w77[LANGUAGES] = {T_w77_en, T_w77_ru, T_w77_ua};

static const char PROGMEM T_w80_en[] = "Light rain showers";
static const char PROGMEM T_w80_ru[] = "Небольшой ливень";
static const char PROGMEM T_w80_ua[] = "Невелика злива";
static const char* PROGMEM txt_w80[LANGUAGES] = {T_w80_en, T_w80_ru, T_w80_ua};

static const char PROGMEM T_w81_en[] = "Moderate rain showers";
static const char PROGMEM T_w81_ru[] = "Ливень";
static const char PROGMEM T_w81_ua[] = "Злива";
static const char* PROGMEM txt_w81[LANGUAGES] = {T_w81_en, T_w81_ru, T_w81_ua};

static const char PROGMEM T_w82_en[] = "Heavy rain showers";
static const char PROGMEM T_w82_ru[] = "Сильный ливень";
static const char PROGMEM T_w82_ua[] = "Сильна злива";
static const char* PROGMEM txt_w82[LANGUAGES] = {T_w82_en, T_w82_ru, T_w82_ua};

static const char PROGMEM T_w85_en[] = "Light snow showers";
static const char PROGMEM T_w85_ru[] = "Снегопад";
static const char PROGMEM T_w85_ua[] = "Снігопад";
static const char* PROGMEM txt_w85[LANGUAGES] = {T_w85_en, T_w85_ru, T_w85_ua};

static const char PROGMEM T_w86_en[] = "Heavy snow showers";
static const char PROGMEM T_w86_ru[] = "Сильный снегопад";
static const char PROGMEM T_w86_ua[] = "Сильний снігопад";
static const char* PROGMEM txt_w86[LANGUAGES] = {T_w86_en, T_w86_ru, T_w86_ua};

static const char PROGMEM T_w95_en[] = "Slight thunderstorm";
static const char PROGMEM T_w95_ru[] = "Небольшая гроза";
static const char PROGMEM T_w95_ua[] = "Невелика гроза";
static const char* PROGMEM txt_w95[LANGUAGES] = {T_w95_en, T_w95_ru, T_w95_ua};

static const char PROGMEM T_w96_en[] = "Thunderstorm";
static const char PROGMEM T_w96_ru[] = "Гроза с градом";
static const char PROGMEM T_w96_ua[] = "Гроза з градом";
static const char* PROGMEM txt_w96[LANGUAGES] = {T_w96_en, T_w96_ru, T_w96_ua};

static const char PROGMEM T_w99_en[] = "Heavy hail";
static const char PROGMEM T_w99_ru[] = "Сильный град";
static const char PROGMEM T_w99_ua[] = "Сильний град";
static const char* PROGMEM txt_w99[LANGUAGES] = {T_w99_en, T_w99_ru, T_w99_ua};

static const char PROGMEM T_w100_en[] = "Unknown%u";
static const char PROGMEM T_w100_ru[] = "Неизвестно%u";
static const char PROGMEM T_w100_ua[] = "Невідомо%u";
static const char* PROGMEM txt_w100[LANGUAGES] = {T_w100_en, T_w100_ru, T_w100_ua};

static const char PROGMEM T_apparent_en[] = "apparent as";
static const char PROGMEM T_apparent_ru[] = "по ощущениям";
static const char PROGMEM T_apparent_ua[] = "відчувається як";
static const char* PROGMEM txt_apparent[LANGUAGES] = {T_apparent_en, T_apparent_ru, T_apparent_ua};

static const char PROGMEM T_humidity_en[] = "Humidity";
static const char PROGMEM T_humidity_ru[] = "Влажность";
static const char PROGMEM T_humidity_ua[] = "Вологість";
static const char* PROGMEM txt_humidity[LANGUAGES] = {T_humidity_en, T_humidity_ru, T_humidity_ua};

static const char PROGMEM T_pressure_en[] = "Pressure";
static const char PROGMEM T_pressure_ru[] = "Давление";
static const char PROGMEM T_pressure_ua[] = "Тиск";
static const char* PROGMEM txt_pressure[LANGUAGES] = {T_pressure_en, T_pressure_ru, T_pressure_ua};

static const char PROGMEM T_cloud_en[] = "Cloudiness";
static const char PROGMEM T_cloud_ru[] = "Облачность";
static const char PROGMEM T_cloud_ua[] = "Хмарність";
static const char* PROGMEM txt_cloud[LANGUAGES] = {T_cloud_en, T_cloud_ru, T_cloud_ua};

static const char PROGMEM T_calm_en[] = " Calm";
static const char PROGMEM T_calm_ru[] = " Штиль";
static const char PROGMEM T_calm_ua[] = " Без вітру";
static const char* PROGMEM txt_calm[LANGUAGES] = {T_calm_en, T_calm_ru, T_calm_ua};

static const char PROGMEM T_wind_en[] = "Wind";
static const char PROGMEM T_wind_ru[] = "Ветер";
static const char PROGMEM T_wind_ua[] = "Вітер";
static const char* PROGMEM txt_wind[LANGUAGES] = {T_wind_en, T_wind_ru, T_wind_ua};

static const char PROGMEM T_wind_speed_en[] = "m/s";
static const char PROGMEM T_wind_speed_ru[] = "м/с";
static const char* PROGMEM txt_wind_speed[LANGUAGES] = {T_wind_speed_en, T_wind_speed_ru, T_wind_speed_ru};

static const char PROGMEM T_wind_speedKM_en[] = "km/h";
static const char PROGMEM T_wind_speedKM_ru[] = "км/ч";
static const char PROGMEM T_wind_speedKM_ua[] = "км/год";
static const char* PROGMEM txt_wind_speedKM[LANGUAGES] = {T_wind_speedKM_en, T_wind_speedKM_ru, T_wind_speedKM_ua};

static const char PROGMEM T_wind_speedK_en[] = "kn";
static const char PROGMEM T_wind_speedK_ru[] = "уз";
static const char PROGMEM T_wind_speedK_ua[] = "вуз";
static const char* PROGMEM txt_wind_speedK[LANGUAGES] = {T_wind_speedK_en, T_wind_speedK_ru, T_wind_speedK_ua};

static const char PROGMEM T_direction_en[] = "direction";
static const char PROGMEM T_direction_ru[] = "направление";
static const char PROGMEM T_direction_ua[] = "напрямок";
static const char* PROGMEM txt_direction[LANGUAGES] = {T_direction_en, T_direction_ru, T_direction_ua};

static const char PROGMEM T_d_northern_en[] = "Northern";
static const char PROGMEM T_d_northern_ru[] = "Северный";
static const char PROGMEM T_d_northern_ua[] = "Північний";
static const char* PROGMEM txt_d_northern[LANGUAGES] = {T_d_northern_en, T_d_northern_ru, T_d_northern_ua};

static const char PROGMEM T_d_north_eastern_en[] = "North-Eastern";
static const char PROGMEM T_d_north_eastern_ru[] = "Северо-восточный";
static const char PROGMEM T_d_north_eastern_ua[] = "Північно-східний";
static const char* PROGMEM txt_d_north_eastern[LANGUAGES] = {T_d_north_eastern_en, T_d_north_eastern_ru, T_d_north_eastern_ua};

static const char PROGMEM T_d_eastern_en[] = "Eastern";
static const char PROGMEM T_d_eastern_ru[] = "Восточный";
static const char PROGMEM T_d_eastern_ua[] = "Східний";
static const char* PROGMEM txt_d_eastern[LANGUAGES] = {T_d_eastern_en, T_d_eastern_ru, T_d_eastern_ua};

static const char PROGMEM T_d_south_eastern_en[] = "South-Eastern";
static const char PROGMEM T_d_south_eastern_ru[] = "Юго-восточный";
static const char PROGMEM T_d_south_eastern_ua[] = "Південно-східний";
static const char* PROGMEM txt_d_south_eastern[LANGUAGES] = {T_d_south_eastern_en, T_d_south_eastern_ru, T_d_south_eastern_ua};

static const char PROGMEM T_d_southern_en[] = "Southern";
static const char PROGMEM T_d_southern_ru[] = "Южный";
static const char PROGMEM T_d_southern_ua[] = "Південний";
static const char* PROGMEM txt_d_southern[LANGUAGES] = {T_d_southern_en, T_d_southern_ru, T_d_southern_ua};

static const char PROGMEM T_d_south_western_en[] = "South-Western";
static const char PROGMEM T_d_south_western_ru[] = "Юго-западный";
static const char PROGMEM T_d_south_western_ua[] = "Південно-західний";
static const char* PROGMEM txt_d_south_western[LANGUAGES] = {T_d_south_western_en, T_d_south_western_ru, T_d_south_western_ua};

static const char PROGMEM T_d_western_en[] = "Western";
static const char PROGMEM T_d_western_ru[] = "Западный";
static const char PROGMEM T_d_western_ua[] = "Західний";
static const char* PROGMEM txt_d_western[LANGUAGES] = {T_d_western_en, T_d_western_ru, T_d_western_ua};

static const char PROGMEM T_d_north_western_en[] = "North-Western";
static const char PROGMEM T_d_north_western_ru[] = "Северо-западный";
static const char PROGMEM T_d_north_western_ua[] = "Північно-західний";
static const char* PROGMEM txt_d_north_western[LANGUAGES] = {T_d_north_western_en, T_d_north_western_ru, T_d_north_western_ua};

static const char PROGMEM T_quote_en[] = "Quote: ";
static const char PROGMEM T_quote_ru[] = "Цитата: ";
static const char* PROGMEM txt_quote[LANGUAGES] = {T_quote_en, T_quote_ru, T_quote_ru};

static const char PROGMEM T_forecast_en[] = "Forecast:";
static const char PROGMEM T_forecast_ru[] = "Прогноз:";
static const char* PROGMEM txt_forecast[LANGUAGES] = {T_forecast_en, T_forecast_ru, T_forecast_ru};

static const char PROGMEM T_Today_en[] = "Today";
static const char PROGMEM T_Today_ru[] = "Сегодня";
static const char PROGMEM T_Today_ua[] = "Сьогодні";

static const char PROGMEM T_Tomorrow_en[] = "Tomorrow";
static const char PROGMEM T_Tomorrow_ru[] = "Завтра";

static const char PROGMEM T_AfterTomorrow_en[] = "After tomorrow";
static const char PROGMEM T_AfterTomorrow_ru[] = "Послезавтра";
static const char PROGMEM T_AfterTomorrow_ua[] = "Післязавтра";

static const char* PROGMEM txt_ForecastDay[FORECAST_DAYS][LANGUAGES] = {
	{T_Today_en, T_Today_ru, T_Today_ua},
	{T_Tomorrow_en, T_Tomorrow_ru, T_Tomorrow_ru},
	{T_AfterTomorrow_en, T_AfterTomorrow_ru, T_AfterTomorrow_ua}
};

// Air Alert translations
static const char PROGMEM T_alert_no_en[] = "No alert";
static const char PROGMEM T_alert_no_ru[] = "Нет тревоги";
static const char PROGMEM T_alert_no_ua[] = "Немає тривоги";
static const char* PROGMEM txt_alert_no[LANGUAGES] = {T_alert_no_en, T_alert_no_ru, T_alert_no_ua};

static const char PROGMEM T_alert_dismiss_en[] = "Alert dismissed";
static const char PROGMEM T_alert_dismiss_ru[] = "Отбой тревоги";
static const char PROGMEM T_alert_dismiss_ua[] = "Відбій тривоги";
static const char* PROGMEM txt_alert_dismiss[LANGUAGES] = {T_alert_dismiss_en, T_alert_dismiss_ru, T_alert_dismiss_ua};

static const char PROGMEM T_aa_tg_alert_en[] = "🚨 Air alert!\n";
static const char PROGMEM T_aa_tg_alert_ru[] = "🚨 Воздушная тревога!\n";
static const char PROGMEM T_aa_tg_alert_ua[] = "🚨 Повітряна тривога!\n";
static const char* PROGMEM txt_aa_tg_alert[LANGUAGES] = {T_aa_tg_alert_en, T_aa_tg_alert_ru, T_aa_tg_alert_ua};

static const char PROGMEM T_aa_no_threats_en[] = "No active threats";
static const char PROGMEM T_aa_no_threats_ru[] = "Нет активных угроз";
static const char PROGMEM T_aa_no_threats_ua[] = "Немає активних загроз";
static const char* PROGMEM txt_aa_no_threats[LANGUAGES] = {T_aa_no_threats_en, T_aa_no_threats_ru, T_aa_no_threats_ua};

static const char PROGMEM T_aa_t0_en[] = "Air alert";
static const char PROGMEM T_aa_t0_ru[] = "Воздушная тревога";
static const char PROGMEM T_aa_t0_ua[] = "Повітряна тривога";
static const char PROGMEM T_aa_t1_en[] = "Artillery threat";
static const char PROGMEM T_aa_t1_ru[] = "Артиллерийская опасность";
static const char PROGMEM T_aa_t1_ua[] = "Артилерійська небезпека";
static const char PROGMEM T_aa_t2_en[] = "Street fighting";
static const char PROGMEM T_aa_t2_ru[] = "Уличные бои";
static const char PROGMEM T_aa_t2_ua[] = "Вуличні бої";
static const char PROGMEM T_aa_t3_en[] = "Chemical threat";
static const char PROGMEM T_aa_t3_ru[] = "Химическая опасность";
static const char PROGMEM T_aa_t3_ua[] = "Хімічна небезпека";
static const char PROGMEM T_aa_t4_en[] = "Nuclear threat";
static const char PROGMEM T_aa_t4_ru[] = "Ядерная опасность";
static const char PROGMEM T_aa_t4_ua[] = "Ядерна небезпека";
static const char PROGMEM T_aa_t5_en[] = "UAV threat";
static const char PROGMEM T_aa_t5_ru[] = "Угроза БПЛА";
static const char PROGMEM T_aa_t5_ua[] = "Загроза БПЛА";
static const char PROGMEM T_aa_t6_en[] = "Missile threat";
static const char PROGMEM T_aa_t6_ru[] = "Ракетная угроза";
static const char PROGMEM T_aa_t6_ua[] = "Ракетна загроза";
static const char PROGMEM T_aa_t7_en[] = "Aerial bomb threat";
static const char PROGMEM T_aa_t7_ru[] = "Угроза КАБ";
static const char PROGMEM T_aa_t7_ua[] = "Загроза КАБ";
static const char PROGMEM T_aa_t8_en[] = "Ballistic threat";
static const char PROGMEM T_aa_t8_ru[] = "Баллистическая угроза";
static const char PROGMEM T_aa_t8_ua[] = "Балістична загроза";
static const char PROGMEM T_aa_t9_en[] = "Explosions";
static const char PROGMEM T_aa_t9_ru[] = "Взрывы";
static const char PROGMEM T_aa_t9_ua[] = "Вибухи";
static const char PROGMEM T_aa_t10_en[] = "Recon drone";
static const char PROGMEM T_aa_t10_ru[] = "Разведывательный дрон";
static const char PROGMEM T_aa_t10_ua[] = "Розвідувальний дрон";
static const char PROGMEM T_aa_t11_en[] = "Yellow alert level";
static const char PROGMEM T_aa_t11_ru[] = "Жёлтый уровень тревоги";
static const char PROGMEM T_aa_t11_ua[] = "Жовтий рівень тривоги";
static const char PROGMEM T_aa_t12_en[] = "Red alert level";
static const char PROGMEM T_aa_t12_ru[] = "Красный уровень тревоги";
static const char PROGMEM T_aa_t12_ua[] = "Червоний рівень тривоги";

static const char* PROGMEM txt_aa_threat[13][LANGUAGES] = {
	{T_aa_t0_en, T_aa_t0_ru, T_aa_t0_ua},
	{T_aa_t1_en, T_aa_t1_ru, T_aa_t1_ua},
	{T_aa_t2_en, T_aa_t2_ru, T_aa_t2_ua},
	{T_aa_t3_en, T_aa_t3_ru, T_aa_t3_ua},
	{T_aa_t4_en, T_aa_t4_ru, T_aa_t4_ua},
	{T_aa_t5_en, T_aa_t5_ru, T_aa_t5_ua},
	{T_aa_t6_en, T_aa_t6_ru, T_aa_t6_ua},
	{T_aa_t7_en, T_aa_t7_ru, T_aa_t7_ua},
	{T_aa_t8_en, T_aa_t8_ru, T_aa_t8_ua},
	{T_aa_t9_en, T_aa_t9_ru, T_aa_t9_ua},
	{T_aa_t10_en, T_aa_t10_ru, T_aa_t10_ua},
	{T_aa_t11_en, T_aa_t11_ru, T_aa_t11_ua},
	{T_aa_t12_en, T_aa_t12_ru, T_aa_t12_ua}
};

#endif
