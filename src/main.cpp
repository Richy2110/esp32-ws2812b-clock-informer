/**
 * @file main.cpp
 * @author Serhii Lebedenko (slebedenko@gmail.com)
 * @brief Clock
 * @version 2.6.1
 * @date 2026-07-09
 * 
 * @copyright Copyright (c) 2021,2022,2023,2024,2025,2026
 */

/*
	Главный файл проекта, в нём инициализация и логика основного цикла.
	"мультизадачность" организована как "кооперативная", через таймеры на millis
*/

#include <Arduino.h>
#include "defines.h"
#include <Buttons.h>
#include <LittleFS.h>
#if USE_I2C == 1
	#include <Wire.h>
#endif
#include "settings.h"
#include "ftp.h"
#include "clock.h"
#include "runningText.h"
#include "wifi_init.h"
#include "ntp.h"
#include "web.h"
#include "dfplayer.h"
#include "demo.h"
#include "telegram.h"
#include "textTiny.h"
#include "digitsOnly.h"
#include "webClient.h"
#include "rtc.h"
#include "barometer.h"
#include "forecaster.h"
#include "nvram.h"
#include "main_translation.h"

#if SENSOR_BUTTON == 1
	Button btn(PIN_BUTTON, INPUT, HIGH); // комбинация для сенсорной кнопки
#else
	Button btn(PIN_BUTTON); // комбинация для обычной кнопки
#endif

TimerMinim autoBrightnessTimer(125);	// Таймер отслеживания показаний датчика света при включенном авторегулировании яркости матрицы
TimerMinim clockTimer(512);				// Таймер, чтобы разделитель часов и минут мигал примерно каждую секунду
TimerMinim scrollTimer(60 - gs.scroll_period);	// Таймер обновления бегущей строки
TimerMinim ntpSyncTimer(3600000U * gs.sync_time_period);  // Таймер синхронизации времени с NTP-сервером 3600000U
TimerMinim clockDate(1000U * gs.show_date_period); // периодичность вывода даты в секундах
TimerMinim textTimer[MAX_RUNNING];		// таймеры бегущих строк
TimerMinim alarmTimer(1000);			// для будильника, срабатывает каждую секунду
TimerMinim alarmStepTimer(5000);		// шаг увеличения громкости будильника
TimerMinim demoTimer(33);				// таймер для теста/демонстрации экрана
TimerMinim timeoutMp3Timer(3600000U * gs.timeout_mp3); // таймер принудительного сброса mp3
TimerMinim syncWeatherTimer(60000U * ws.sync_weather_period); // таймер обновления информации о погоде из интернета
TimerMinim quoteUpdateTimer(900000U * (qs.update+1));	// периодичность обновления цитат
TimerMinim showTermTimer(1000U * ws.term_period);	// таймер для показа информации о температуре
TimerMinim forecasterTimer(1800000U);	// время обновления данных для предсказателя погоды, всегда 30 минут
TimerMinim syncForecastTimer(3600000U * ws.sync_forecast_period); // периодичность обновления погоды на три дня
TimerMinim airAlertTimer(30000U); // минимальная разрешенная частота REST API JAAM
bool airAlertAnnounceOnBoot = true;
unsigned long wifiResetRequestTime = 0;		// 0 — сброс WiFi не запрошен, иначе millis() момента запроса
TimerMinim timerCheckMp3Play(200);			// проверка, точного состояния dfplayer

// файловая система подключена
bool fs_isStarted = false;
// время начала работы будильника
time_t alarmStartTime = 0;
// яркость прошлого цикла
int16_t old_brightness = 5000;
// текущее показание датчика света
int16_t current_light_sensor = 0;
// состояние датчика движения
bool cur_motion = false;
// индикация движения
bool fl_led_motion = false;
// время последней сработки датчика движения
unsigned long last_move = 0;
// время последнего отключения экрана
unsigned long last_screen_no5V = 0;
// флаг отработки действия датчика движения
bool fl_action_move = true;
// разрешение выводить бегущую строку (уведомления, день недели и число)
bool fl_run_allow = true;
// буфер под вывод даты / времени (в юникоде 1 буква = 2 байта)
char timeString[100];
// работает тест/демо режим
bool fl_demo = false;
// флаг требования сброса пароля
bool fl_password_reset_req = false;
// флаг наличия питания
bool fl_5v = true;
static uint32_t powerStateSince = 0;
static bool powerCandidateState = true;
static uint32_t powerCandidateSince = 0;
static const uint32_t POWER_STATE_DEBOUNCE_MS = 2000UL;
// Разрешение отображения на матрице
bool fl_allowLEDS = true;
// Текущая мелодия будильника, которая должна играть
uint8_t active_alarm = 0;
// разрешение увеличения яркости
bool fl_bright_boost = false;
// старое значение fl_bright_boost
bool old_bright_boost = true;
static int16_t filtered_brightness = -1;
// статус процесса загрузки
uint8_t boot_stage = 1;
// строки для моментального временного отображения
temp_text messages[MAX_TMP_MESSAGES];
// время последнего включения циферблата
unsigned long last_time_display = 0;
// сдвиг гаммы
uint8_t hue_shift = 0;
// функция двойного нажания
uint8_t dclick_func = 0;
// количество сбоев получения погоды
uint8_t errors_weather = 0;
// количество сбоев получения прогноза погоды
uint8_t errors_forecast = 0;
// количество сбоев получения цитат
uint8_t errors_quotes = 0;
// количество сбоев получения статуса воздушной тревоги
uint8_t errors_airalert = 0;

#ifdef ESP32
	TaskHandle_t TaskWeb;
	TaskHandle_t TaskAlarm;
	void TaskWebCode( void * pvParameters );
	void TaskAlarmCode( void * pvParameters );
	esp_chip_info_t chip_info;
	SemaphoreHandle_t httpMutex; // нужно в редких случая, чтобы развести запросы к погоде и отправку сообщений в телеграм
#endif

void setup() {
	Serial.begin(115200);
	Serial.println(PSTR("Starting..."));
	#ifdef LED_MOTION
		pinMode(LED_MOTION, OUTPUT);
	#endif
	#ifdef PIN_MOTION
		pinMode(PIN_MOTION, INPUT);
	#endif
	#ifdef PIN_5V
		pinMode(PIN_5V, INPUT);
		fl_5v = digitalRead(PIN_5V);
		powerCandidateState = fl_5v;
		powerStateSince = millis();
		powerCandidateSince = powerStateSince;
	#endif
	pinMode(PIN_RELAY, OUTPUT);
	digitalWrite(PIN_RELAY, RELAY_OFF);
	dfSerialInit();
	delay(RELAY_OP_TIME); // задержка на время срабатывания (выключения) рэле. А вообще должно было стоять рэле LOW и тогда после старта оно бы сразу было выключено.
	display_setup();
	randomSeed(analogRead(PIN_PHOTO_SENSOR)+analogRead(PIN_PHOTO_SENSOR));
	// screenIsFree = true;
	// initRString(PSTR("..."),1,8);
	initRString(PSTR("boot"),1,7); //5
	display_tick(false);
	clearALL();
	#ifdef ESP32
		esp_chip_info(&chip_info); // get the ESP32 chip information
	#endif
	#if USE_I2C == 1
		// поиск всех устройств i2c
		Wire.begin();
		for( uint8_t i=0; i<127; i++ ) {
			Wire.beginTransmission(i);
			if( Wire.endTransmission() == 0 ) {
				LOG(printf_P, PSTR("I2C device found at address 0x%02X: "), i);
				if( i == 0x38 ) {
					LOG(print, PSTR("Humidity sensor AHT10/AHT20"));
				} else
				if( i >= 0x50 && i <= 0x57 ) {
					LOG(print, PSTR("EEPROM AT24Cxx"));
					eeprom_chip = i; // - 0x50;
				} else
				if( i == 0x68 ) {
					LOG(print, PSTR("RTC DS1307/DS3231"));
					if( eeprom_chip == 0x50 ) rtc_chip = 1;
				} else
				if( i == 0x76 ) {
					LOG(print, PSTR("alternate BMP280"));
					address_bme280 = i;
				} else
				if( i == 0x77 ) {
					LOG(print, PSTR("Pressure sensor BMP085/BMP180/BMP280/BME280"));
					address_bme280 = i;
				} else {
					LOG(print, PSTR("Unknown device"));
				}
				LOG(println, PSTR(" found"));
			}
		}
	#endif
}

bool boot_check() {
	if( ! screenIsFree ) {
		if(scrollTimer.isReady()) display_tick();
		return true;
	}
	switch (boot_stage)	{
		case 1: // попытка подключить диск
			if( LittleFS.begin() ) {
				if( LittleFS.exists(F("/index.html")) ) {
					fs_isStarted = true; // встроенный диск подключился
					LOG(println, PSTR("LittleFS mounted"));
				} else {
					LOG(println, PSTR("LittleFS is empty"));
					initRString(txt_disk_empty[gs.language]);
				}
			} else {
				LOG(println, PSTR("ERROR LittleFS mount"));
				initRString(txt_disk_error[gs.language]);
			}
			break;
		case 2: // проверка наличия NVRAM
			#if USE_I2C == 1 && USE_NVRAM == 1
			if( ! nvram_init()) {
				LOG(println, PSTR("Couldn't find NVRAM"));
				initRString(txt_nvram_error[gs.language]);
			}
			#endif
			break;
		case 3: // Загрузка или создание файла конфигурации
			if(!load_config_main()) {
				if( ! LittleFS.exists(F("/config.json")) ) {
					LOG(println, PSTR("Create new config file"));
					//  Создаем файл запив в него данные по умолчанию, только если файла нет вообще
					save_config_main();
					initRString(txt_config_new[gs.language]);
				} else {
					LOG(println, PSTR("Config file was not loaded; keeping existing file"));
				}
			}
			break;
		case 4: // Загрузка или создание файла со списком будильников
			if(!load_config_alarms()) {
				if( ! LittleFS.exists(F("/alarms.json")) ) {
					LOG(println, PSTR("Create new alarms file"));
					save_config_alarms(); // Создаем файл, только если файла нет вообще
					initRString(txt_alarms_new[gs.language]);
				} else {
					LOG(println, PSTR("Alarms file was not loaded; keeping existing file"));
				}
			}
			break;
		case 5: // Загрузка или создание файла со списком бегущих строк
			if(!load_config_texts()) {
				if( ! LittleFS.exists(F("/texts.json")) ) {
					LOG(println, PSTR("Create new texts file"));
					save_config_texts(); // Создаем файл, только если файла нет вообще
					initRString(txt_texts_new[gs.language]);
				} else {
					LOG(println, PSTR("Texts file was not loaded; keeping existing file"));
				}
			}
			break;
		case 6: // Файл хранящий текущий статус "охраны" на случай перезагрузки
			if(!load_config_security()) {
				if( ! LittleFS.exists(F("/security.json")) ) {
					LOG(println, PSTR("Create new security file"));
					save_config_security();	// Создаем файл, только если файла нет вообще
					initRString(txt_security_new[gs.language]);
				} else {
					LOG(println, PSTR("Security file was not loaded; keeping existing file"));
				}
			}
			break;
		case 7: // Загрузка или создание файла с настройками телеграм клиента
			if(!load_config_telegram()) {
				if( ! LittleFS.exists(F("/telegram.json")) ) {
					LOG(println, PSTR("Create new telegram file"));
					save_config_telegram();	// Создаем файл, только если файла нет вообще
					initRString(txt_telegram_new[gs.language]);
				} else {
					LOG(println, PSTR("Telegram file was not loaded; keeping existing file"));
				}
			}
			break;
		case 8: // Загрузка или создание файла с настройками цитат
			if( ! load_config_quote()) {
				if( ! LittleFS.exists(F("/quote.json")) ) {
					LOG(println, PSTR("Create new quote file"));
					save_config_quote(); // Создаем файл, только если файла нет вообще
					initRString(txt_quote_new[gs.language]);
				} else {
					LOG(println, PSTR("Quote file was not loaded; keeping existing file"));
				}
			}
			break;
		case 9: // Загрузка или создание файла с настройками погоды
			if( ! load_config_weather()) {
				if( ! LittleFS.exists(F("/weather.json")) ) {
					LOG(println, PSTR("Create new weather file"));
					save_config_weather(); // Создаем файл
					initRString(txt_weather_new[gs.language]);
				} else {
					LOG(println, PSTR("Weather config was not loaded; keeping existing file"));
				}
			}
			break;
		case 10: // Подключение к модулю RTC и первичная установка времени
			#if USE_I2C == 1 && USE_RTC == 1
			switch(rtc_init()) {
				case 0:
					LOG(println, PSTR("Couldn't find RTC"));
					initRString(txt_rtc_error[gs.language]);
					break;
				case 2:
					LOG(println, PSTR("RTC init"));
					initRString(txt_rtc_init[gs.language]);
					break;
				default:
					fl_timeNotSync = false;
					LOG(printf_P, PSTR("current RTC time: %s "), clockCurrentText(timeString));
					LOG(println, dateCurrentTextShort(timeString));
					break;
			}
			#endif
			break;
		case 11: // Проверка наличия барометра
			#if USE_I2C == 1 && USE_BMP == 1
			if( ! barometer_init()) {
				LOG(println, PSTR("Couldn't find BMP module"));
				initRString(txt_bmp_error[gs.language]);
			}
			#endif
			break;
		case 12: // Подключение к WiFi или запуск режима AP и портала подключения
			wifi_setup();
			break;
		case 13: // Инициализация телеграм-бота
			init_telegram();
			break;
		case 14: // Сброс таймеров обновления погоды и цитат, для быстрого первого запроса
			syncWeatherTimer.setNext(5000);
			quoteUpdateTimer.setNext(9000);
			syncForecastTimer.setNext(15000);
			break;
		case 15: // чтение настроек кукушки
			if( ! load_config_cuckoo()) {
				if( ! LittleFS.exists(F("/cuckoo.json")) ) {
					LOG(println, PSTR("Create new cuckoo file"));
					save_config_cuckoo(); // даже если dfplayer не подключен, по тихому создать файл настроек, только если файла нет вообще
					#ifdef SRX
					initRString(txt_cuckoo_new[gs.language]);
					#endif
				} else {
					LOG(println, PSTR("Cuckoo file was not loaded; keeping existing file"));
				}
			}
			break;

		default:
			boot_stage = 0;
			initRString(gs.str_hello);
			#ifdef ESP32
			// создание задачи для FreeRTOS, которая будет исполняться на отдельном ядре, чтобы не тормозить и не сбивать основной цикл
			// для esp32-c3 это не имеет большого значения, так как там всего одно ядро, но и хуже не будет
			// если ядра два, то на #0 крутится wifi и сервисы, а на #1 задача "Arduino". Если ядро одно, то на #0 будет несколько задач.
			xTaskCreatePinnedToCore(
							TaskWebCode, /* Task function. */
							"TaskWeb",   /* name of task. */
							10000,       /* Stack size of task */
							NULL,        /* parameter of the task */
							1,           /* priority of the task */
							&TaskWeb,    /* Task handle to keep track of created task */
							0);          /* pin task to core 0 */                  
			xTaskCreatePinnedToCore(
							TaskAlarmCode, /* Task function. */
							"TaskAlarm", /* name of task. */
							10000,       /* Stack size of task */
							NULL,        /* parameter of the task */
							1,           /* priority of the task */
							&TaskAlarm,  /* Task handle to keep track of created task */
							0);          /* pin task to core 0 */                  
			#endif
			LOG(println, PSTR("Clock started"));
			return false;
	}
	boot_stage++;
	return true;
}

// Время для повторного запроса при сбое сети
uint32_t networkErrorPenalty(uint8_t& errorCounter) {
	uint32_t penalty = 0; // ноль означает один полный интервал из настроек
	if (errorCounter < NET_RETRY_COUNT) {
		errorCounter++;
		penalty = errorCounter * NET_RETRY_TIME; // интервал каждой следующей попытки увеличивается 
	} else {
		errorCounter = 0;
	}
	LOG(printf_P,PSTR("Retry: %u, penalty: %lu\n"), errorCounter, (unsigned long)penalty);
	return penalty * 1000UL;
}

// все функции, которые используют сеть, из основного цикла для возможности работы на втором ядре esp32
void network_pool() {
	static bool telegramNetworkConnected = false;
	wifi_process();
	tb_tick();
	http_tick();
	if( wifi_isConnected ) {
		if (!telegramNetworkConnected) tb_network_reconnected();
		telegramNetworkConnected = true;
		// установка времени по ntp.
		if ( fl_timeNotSync || fl_needStartTime )
			// первичная установка времени. Если по каким-то причинам опрос не удался, повторять не чаще, чем раз в секунду.
			if( alarmStepTimer.isReady() ) syncTime();
		if (ntpSyncTimer.isReady()) // это плановая синхронизация, не критично, если опрос не прошел
			syncTime();
		// запуск сервисов, которые должны запуститься после запуска сети. (сеть должна подниматься в фоне)
		ftp_process();
		web_process();
		// если файловая система пустая, то включить FTP, чтобы можно было просто скопировать файлы.
		if ( ! fs_isStarted && ! ftp_isAllow && screenIsFree ) {
			ftp_isAllow = true;
			sprintf_P(timeString, txt_ftp_enable[gs.language], wifi_currentIP().c_str());
			initRString(timeString);
		}
		if (fl_run_allow) {
			// обновление цитат с сервера
			if (qs.enabled && quoteUpdateTimer.isReady()) {
				quoteUpdate();
			}
			// обновление погоды с сервера
			if(ws.weather && syncWeatherTimer.isReady()) {
				weatherUpdate();
			}
			// обновление прогноза погоды
			if(ws.forecast && syncForecastTimer.isReady()) {
				weatherUpdate(FORECAST);
			}
			// при сбоях сети будет выводится старая информация
		}
		if(aas.enable) {
			airAlertWebsocketLoop(airAlertAnnounceOnBoot);
			if (airAlertWebsocketHasState()) airAlertAnnounceOnBoot = false;
		}
		if(aas.enable && airAlertTimer.isReady() && !airAlertWebsocketHasState()) {
			// Не заменять стартовую надпись: первый статус показать после её окончания.
			if (airAlertAnnounceOnBoot && !screenIsFree) {
				airAlertTimer.setNext(500);
			} else {
				airAlertUpdate(airAlertAnnounceOnBoot);
			}
		}
		// если был отправлен запрос на NTP сервер, то подождать и выполнить операции, как будто он выполнился
		if( fl_ntpRequestIsSend )
			if( syncTime() )
				if( gs.tz_adjust && ! ws.weather ) weatherUpdate();
	} else {
		telegramNetworkConnected = false;
	}
}

// выключение всех активных в данный момент будильников
void alarmsStop() {
	// для начала надо остановить проигрывание мелодии и сбросить таймер активности
	alarmStartTime = 0;
	delay(10);
	// mp3_disableLoop();
	// delay(10);
	mp3_stop();
	// устанавливается флаг, что все активные сейчас будильники отработали
	for(uint8_t i=0; i<MAX_ALARMS; i++)
		if(alarms[i].settings & 1024)
			alarms[i].settings |= 2048;
}

static int16_t readPhotoSensor() {
	static uint16_t ring[5];
	static uint8_t ringIdx = 0;
	static bool ringInit = false;

	uint32_t acc = 0;
	for (uint8_t i = 0; i < 4; i++) acc += analogRead(PIN_PHOTO_SENSOR);
	const uint16_t raw = (uint16_t)((acc + 2) >> 2);

	if (!ringInit) {
		for (uint8_t i = 0; i < 5; i++) ring[i] = raw;
		ringInit = true;
		filtered_brightness = raw;
		return filtered_brightness;
	}

	ring[ringIdx] = raw;
	ringIdx = (ringIdx + 1) % 5;

	uint16_t sorted[5];
	for (uint8_t i = 0; i < 5; i++) sorted[i] = ring[i];
	for (uint8_t i = 1; i < 5; i++) {
		uint16_t value = sorted[i];
		int8_t j = i - 1;
		while (j >= 0 && sorted[j] > value) {
			sorted[j + 1] = sorted[j];
			j--;
		}
		sorted[j + 1] = value;
	}

	const int16_t median = (int16_t)sorted[2];
	const int32_t diff = (int32_t)median - filtered_brightness;
	filtered_brightness += (diff >= 0 ? (diff + 2) : (diff - 2)) / 4;
	return filtered_brightness;
}

// функция которая отвечает за будильник вынесена из основного цикла из-за медленной работы с dfPlayer. Часы будут продолжать идти, web будет недоступен
// возможны перезагрузки ядра, надо тестировать
void alarms_pool() {
	int16_t m = 0; // время в минутах от полуночи
	bool fl_doit = false;
	bool fl_save = false;
	tm t;

	if(alarmTimer.isReady()) {
		fl_save = false;
		t = getTime();
		// проверка времени работы бегущей строки
		m = t.tm_hour*60+t.tm_min;
		const bool previousRunAllow = fl_run_allow;
		fl_run_allow = gs.run_allow == 0 || (gs.run_allow == 1 && m >= gs.run_begin && m <= gs.run_end);
		if (!previousRunAllow && fl_run_allow && aas.enable && aas.telegram_messages) {
			airAlertNotifyCurrent();
		}

		fl_bright_boost = gs.boost_mode != 0 && 
			((gs.boost_mode > 0 && gs.boost_mode < 5 && m >= sunrise && m <= sunset) ||
			(gs.boost_mode == 5 && m >= gs.bright_begin && m <= gs.bright_end));
		// сдвиг гаммы от времени суток.
		hue_shift = uint8_t(240 - m/5 - (gs.hue_shift-1)*64);
		// работа кукушки
		#ifdef SRX
		static uint8_t cuckoo_last = t.tm_hour;
		static uint8_t cuckoo_stage = 0;
		const bool cuckooTimeAllowed =
			cs.start_time <= cs.end_time
				? m >= cs.start_time && m <= cs.end_time
				: m >= cs.start_time || m <= cs.end_time;
		if (fl_run_allow && cuckooTimeAllowed && t.tm_min == 0 &&
			cs.enable && cuckoo_last != t.tm_hour) {
			// нулевая минута не важно какого часа, надо включить кукушку
			// кукушка дожна прокукукать два файла, один собственно ку-ку, второй - назвать время.
			if (timerCheckMp3Play.isReady()) mp3_isPlay(); // нужно для чипов с проблемной обратной связью
			if (!mp3_playNow) { // сейчас ничего не играет, иначе кукушка пролетает мимо
				if (cuckoo_stage == 0) { // стадия 1
					mp3_disableLoop();
					mp3_volume(cs.volume);
					if (cs.cuckoo) {
						LOG(println, PSTR("cuckoo stage1"));
						// проиграть кукушку и переёти к второй стадии
						mp3_playInFolder(cs.folder, cs.cuckoo);
					}
					cuckoo_stage++;
				} else {
					if (cs.zero) {
						LOG(println, PSTR("cuckoo stage2"));
						// проиграть файл с времененм
						mp3_playInFolder(cs.folder, cs.zero + t.tm_hour);
					}
					cuckoo_last = t.tm_hour; // в этом часу кукушка уже отработала, ждём следующего часа
					cuckoo_stage = 0;
				}
			}
		}
		#endif
		// перебор всех будильников, чтобы найти активный
		for(uint8_t i=0; i<MAX_ALARMS; i++)
			if(alarms[i].settings & 512) {
				// активный будильник найден, проверка времени срабатывания
				if(alarms[i].time == m) {
					// защита от повторного запуска
					if(!(alarms[i].settings & 1024)) {
						// определение других критериев срабатывания
						fl_doit = false;
						switch ((alarms[i].settings >> 7) & 3) {
							case 0: // разово
							case 1: // каждый день
								fl_doit = true;
								break;
							case 2: // по дням
								if((alarms[i].settings >> t.tm_wday) & 1)
									fl_doit = true;
						}
						if(fl_doit) { // будильник сработал
							if(alarmStartTime == 0) {
								active_alarm = i;
								// mp3_reread(); // перечитать количество треков, почему-то без этого может не запуститься
								mp3_enableLoop(); // зациклить мелодию
								delay(10);
								mp3_volume(gs.volume_start);
								delay(10);
								// cur_Volume = gs.volume_start;
								mp3_play(alarms[i].melody); // запустить мелодию
								alarmStepTimer.reset();
								alarmStartTime = getTimeU(); // чтобы избежать конфликтов между будильниками на одно время и отсчитывать максимальное время работы
								last_move = millis(); // сброс времени последнего движения, иначе будильник может выключится уже на первой секунде
							}
							alarms[i].settings = alarms[i].settings | 1024; // установить флаг активности
						}
					}
				} else if(alarms[i].settings & 2048) { // будильник уже разбудил
					alarms[i].settings &= ~(3072U); // сбросить флаги активности
					if(((alarms[i].settings >> 7) & 3) == 0) { // это разовый будильник, надо отключить и сохранить настройки
						alarms[i].settings &= ~(512U);
						fl_save = true;
					}
				}
			}
		if(fl_save) save_config_alarms();
	}
	// плавное увеличение громкости и ограничение на время работы будильника
	if(alarmStartTime && alarmStepTimer.isReady()) {
		if(screenIsFree && alarms[active_alarm].text.length() > 0) {
			// вывод текста только на время работы будильника
			initRString(alarms[active_alarm].text, alarms[active_alarm].color_mode > 0 ? alarms[active_alarm].color_mode: alarms[active_alarm].color);
		}
		if(!mp3_isPlay()) {
			// мелодия не запустилась, повторить весь цикл сначала. Редко, но случается :(
			mp3_reread();
			mp3_enableLoop();
			delay(10);
			mp3_play(alarms[active_alarm].melody);
			alarmStartTime = getTimeU();
			last_move = millis();
		} else
			// мелодия играет, увеличить громкость на единицу
			if(cur_Volume<gs.volume_finish) mp3_volume(++cur_Volume);
		if(alarmStartTime + gs.max_alarm_time * 60 < getTimeU()) alarmsStop(); // будильник своё отработал, наверное не разбудил
	}
	if(!alarmStartTime) airAlertSoundLoop();
}

void loop() {
	int16_t i = 0;
	bool fl_doit = false;
	bool fl_save = false;
	tm t;

	if( boot_stage ) {
		if( boot_check() ) return;
	}

	#ifdef ESP8266
	network_pool();
	#endif

	if( mp3_isInit ) mp3_check();
	btn.tick();

	// Долгое нажатие — справка по кнопке и отмена ожидания сброса WiFi
	if (btn.isHolded()) {
		wifiResetRequestTime = 0;
		initRString(txt_btn_menu[gs.language], CRGB::Cyan);
	}

	// Завершённая серия кликов
	if (btn.hasClicks()) {
		const uint8_t clicks = btn.getClicks();
		if (wifiResetRequestTime) {
			// Подтверждение сброса WiFi двойным кликом, остальное — отмена
			wifiResetRequestTime = 0;
			if (clicks == 2) {
				wifi_resetSettings();
				wifi_startConfig(true);
				initRString(txt_wifi_reset_done[gs.language], CRGB::OrangeRed);
			} else {
				initRString(txt_wifi_reset_cancelled[gs.language], CRGB::Red);
			}
			fl_password_reset_req = false;
		} else {
			switch (clicks) {
				case 1: // 1 клик — выключить будильник или показать статус тревоги
					if (alarmStartTime) {
						alarmsStop();
						initRString(txt_alarm_stopped[gs.language], CRGB::Green);
					} else if (aas.enable) {
						uint32_t alertColor = aas.state
							? (aas.alert_level == 2 ? aas.color_red : aas.color_yellow)
							: (aas.color_mode_off > 0 ? aas.color_mode_off : aas.color_off);
						initRString(aas.state ? txt_alert_on[gs.language] : txt_alert_off[gs.language], alertColor);
					} else {
						initRString(txt_alert_disabled[gs.language], CRGB::White);
					}
					fl_password_reset_req = false;
					break;
				case 2: // 2 клика — показать текущий IP-адрес
					initRString("IP: " + wifi_currentIP());
					fl_password_reset_req = false;
					break;
				case 3: // 3 клика — запрос подтверждения сброса WiFi
					wifiResetRequestTime = millis() ? millis() : 1;
					initRString(txt_wifi_reset_prompt[gs.language], CRGB::Yellow);
					break;
			}
		}
	}

	// Таймаут ожидания подтверждения сброса WiFi (20 сек)
	if (wifiResetRequestTime && (millis() - wifiResetRequestTime > 20000UL)) {
		wifiResetRequestTime = 0;
		initRString(txt_wifi_reset_cancelled[gs.language], CRGB::Red);
	}

	// проверка наличия напряжения 5 Вольт
	#ifdef PIN_5V
	const uint32_t now = millis();
	const bool powerInputState = digitalRead(PIN_5V);
	if(powerInputState != powerCandidateState) {
		powerCandidateState = powerInputState;
		powerCandidateSince = now;
	}
	if(powerCandidateState != fl_5v && now - powerCandidateSince >= POWER_STATE_DEBOUNCE_MS) {
		const uint32_t stateDuration = powerCandidateSince - powerStateSince;
		powerStateSince = powerCandidateSince;
		fl_5v = powerCandidateState;
		if(sec_enable) save_log_file(fl_5v ? SEC_TEXT_POWERED: SEC_TEXT_POWEROFF);
		if(ts.notify_power) {
			tm eventTime = getTime();
			char eventText[24];
			char durationText[48];
			char notification[256];
			const bool timeIsValid = eventTime.tm_year + 1900 >= 2024;
			const char* eventClock = txt_power_time_unknown[gs.language];
			if(timeIsValid) {
				snprintf_P(eventText, sizeof(eventText), PSTR("%02u:%02u"), eventTime.tm_hour, eventTime.tm_min);
				eventClock = eventText;
			}

			const uint32_t seconds = stateDuration / 1000UL;
			const uint32_t days = seconds / 86400UL;
			const uint32_t hours = (seconds % 86400UL) / 3600UL;
			const uint32_t minutes = (seconds % 3600UL) / 60UL;
			snprintf_P(durationText, sizeof(durationText), txt_power_duration[gs.language],
				(unsigned long)days, (unsigned long)hours, (unsigned long)minutes,
				(unsigned long)(seconds % 60UL));
			snprintf_P(notification, sizeof(notification),
				fl_5v ? txt_power_on[gs.language] : txt_power_off[gs.language],
				eventClock, durationText);
			tb_send_msg(notification);
		}
		fl_allowLEDS = fl_5v;
		// если нет питания и режим энергосбережения включен - снизить яркость на минимум
		if(!fl_5v && gs.energy_saver) {
			set_brightness(1);
			old_brightness = 1;
		} else if(fl_5v) {
			digitalWrite(PIN_RELAY, RELAY_OFF);
			if(gs.bright_mode==2) set_brightness(gs.bright0);
		} else if(!fl_5v && !gs.energy_saver && gs.bright_mode==2) {
			// когда энергосберегающий режим отключен, применить текущую яркость даже без 5V
			set_brightness(gs.bright0);
			old_brightness = -1;
		}
	}
	#endif

	#ifdef PIN_MOTION
	// проверка статуса датчика движения
	if(digitalRead(PIN_MOTION) != cur_motion) {
		cur_motion = ! cur_motion;
		fl_led_motion = gs.show_move || alarmStartTime ? cur_motion: false;
		#ifdef LED_MOTION
		digitalWrite(LED_MOTION, fl_led_motion);
		#endif
		last_move = millis(); // как включение, так и выключение датчика сбрасывает таймер
		fl_action_move = cur_motion;
		if(!fl_5v) {
			// если питания нет, а датчик движения сработал, то питать матрицу от аккумулятора, но не раньше, чем пройдёт задержка max_move/2
			if(cur_motion && millis()-last_screen_no5V>(gs.max_move)*500L) {
				fl_allowLEDS = cur_motion;
				digitalWrite(PIN_RELAY, RELAY_OP(cur_motion));
				if(fl_allowLEDS && screenIsFree) {
					// если на экране должно быть время, то сразу его отрисовать
					// иначе на экране будет непонятно что. Если бежит строка, то
					// время обновления и так маленькое, естественным путём перерисует
					delay(RELAY_OP_TIME); // задержка на время срабатывания рэле
					screenIsFree = false;
					display_tick();
				}
			}
		}
	}
	// выключение матрицы с задержкой ИЛИ по таймауту, если нет питания 5V
	if((
		!fl_5v && !cur_motion && fl_allowLEDS && millis()-last_move>(gs.delay_move+2)*1000UL
		) || (
		!fl_5v && fl_allowLEDS && millis()-last_move>(gs.max_move)*1000UL
	)) {
		fl_allowLEDS = false;
		last_screen_no5V = millis();
		digitalWrite(PIN_RELAY, RELAY_OFF);
	}
	// Задержка срабатывания действий при сработке датчика движения, для уменьшения ложных срабатываний
	if(fl_action_move && millis()-last_move>gs.delay_move*1000UL) {
		fl_action_move = false;
		// остановить будильник если сработал датчик движения
		if(alarmStartTime) alarmsStop();
		// отправка уведомления
		if(sec_enable && ts.use_move) {
			tb_send_msg(txt_sec_move[gs.language]);
			save_log_file(SEC_TEXT_MOVE);
		}
	}
	#else
	// заглушка, чтобы отключать экран даже, если нет датчика движения, но активен ночной режим. Просто отключать пока не закончится ночной режим.
	if((gs.dsp_off && ! fl_run_allow) == fl_allowLEDS) fl_allowLEDS = !(gs.dsp_off && ! fl_run_allow);
	#endif
	if (airAlertNightDisplayActive()) fl_allowLEDS = true;

	// обновление данных (температура и давление) для автономного предсказания погоды, не путать с интернетом
	if(forecasterTimer.isReady()) {
		forecaster_update_data();
	}

	if(autoBrightnessTimer.isReady() && (fl_5v || !gs.energy_saver)) {
		int16_t cur_brightness = readPhotoSensor();
		current_light_sensor = cur_brightness; // сохраняем текущее значение датчика света
		// "охранная" функция: сравнение сглаженной освещённости с интервалом 2 секунды
		static int16_t sec_old_brightness = -1;
		static unsigned long sec_brightness_time = 0;
		if (sec_old_brightness < 0) {
			sec_old_brightness = cur_brightness;
			sec_brightness_time = millis();
		} else if (millis() - sec_brightness_time >= 2000UL) {
			int16_t sec_min = cur_brightness > sec_old_brightness ? sec_old_brightness : cur_brightness;
			if (sec_enable && ts.use_brightness &&
				abs(cur_brightness - sec_old_brightness) > (sec_min > 0 ? (sec_min >> 3) + 2 : 2)) {
				char buf[80];
				sprintf_P(buf, txt_sec_brightness[gs.language], sec_old_brightness, cur_brightness);
				tb_send_msg(buf);
				save_log_file(SEC_TEXT_BRIGHTNESS);
			}
			sec_old_brightness = cur_brightness;
			sec_brightness_time = millis();
		}
		int16_t min_brightness = cur_brightness > old_brightness ? old_brightness: cur_brightness; 
		// загрубление датчика освещённости. Чем ярче, тем больше разброс показаний
		if(abs(cur_brightness-old_brightness)>(min_brightness>0?(min_brightness>>4)+1:0) || fl_bright_boost != old_bright_boost) {
			// усиление показаний датчика
			uint16_t val = gs.bright_boost!=100 ? cur_brightness*gs.bright_boost/100: cur_brightness;
			// дополнительная яркость по времени
			uint8_t add_val = fl_bright_boost ? gs.bright_add: 0;
			switch(gs.bright_mode) {
				#ifdef ESP32
				case 0: // полный автомат от 1 до 255
					set_brightness(constrain((val >> 4) + 1 + add_val, 1, 255));
					break;
				case 1: // автоматический с ограничителем
					set_brightness(constrain((( val * gs.bright0 ) >> 12) + 1 + add_val, 1,255));
					break;
				default: // ручной
					set_brightness(constrain((uint16_t)gs.bright0 + (uint16_t)add_val, 1, 255));
				#else
				case 0: // полный автомат от 1 до 255
					set_brightness(constrain((val >> 2) + 1 + add_val, 1, 255));
					break;
				case 1: // автоматический с ограничителем
					set_brightness(constrain((( val * gs.bright0 ) >> 10) + 1 + add_val, 1,255));
					break;
				default: // ручной
					set_brightness(constrain((uint16_t)gs.bright0 + (uint16_t)add_val, 1, 255));
				#endif
			}
			old_brightness = cur_brightness;
			old_bright_boost = fl_bright_boost;
		}
	}

	#ifdef ESP8266
	alarms_pool();
	#endif

	// если экран освободился, то выбор, что сейчас надо выводить.
	// Ночное сообщение тревоги должно выводиться даже при остановленных обычных строках.
	const bool nightAlertWaiting = !fl_run_allow &&
		messages[MESSAGE_AIRALERT].count > 0 && airAlertNightDisplayActive();
	if((fl_run_allow || nightAlertWaiting) && alarmStartTime == 0 &&
		millis()-last_time_display > 1000UL*gs.minim_show)  {
		fl_save = false;
		// в приоритете бегущая строка
		for(i=0; fl_run_allow && i<MAX_RUNNING; i++)
			if(screenIsFree && fl_run_allow) // дополнительная проверка нужна потому, что статус может поменяться в каждом цикле
				if(textTimer[i].isReady() && (texts[i].repeat_mode & 512)) {
					fl_doit = false;
					t = getTime();
					switch ((texts[i].repeat_mode >> 7) & 3) {
						case 0: // всегда, пока включён
							fl_doit = true;
							break;
						case 1: // по дате, в конкретный день месяца
							if(((texts[i].repeat_mode >> 10) & 31) == t.tm_mday)
								fl_doit = true;
							break;
						case 2: // по дням недели
							if((texts[i].repeat_mode >> t.tm_wday) & 1)
								fl_doit = true;
							break;
						default: // до конца дня
							if(((texts[i].repeat_mode >> 10) & 31) == t.tm_mday)
								fl_doit = true;
							else {
								texts[i].repeat_mode &= 511;
								fl_save = true;
							}
					}
					if(fl_doit) initRString(texts[i].text, texts[i].color_mode > 0 ? texts[i].color_mode: texts[i].color);
				}
		if(fl_save) save_config_texts();
		// затем строки для "моментального" отображения
		for(i=0; i<MAX_TMP_MESSAGES; i++) {
			if(screenIsFree && (fl_run_allow ||
				(i == MESSAGE_AIRALERT && nightAlertWaiting)))
				if( messages[i].count > 0 && messages[i].timer.isReady() ) {
					if(i == MESSAGE_AIRALERT) airAlertPrepareNextDisplay();
					initRString(messages[i].text, messages[i].color);
					messages[i].count--;
				}
		}
		// затем температура и давление
		if(fl_run_allow && fl_barometerIsInit && screenIsFree && showTermTimer.isReady()) {
			if(ws.tiny_term)
				printTinyText(currentPressureTemp(timeString, true),
					ws.term_color_mode > 0 ? ws.term_color_mode: ws.term_color, 1);
			else
				initRString(currentPressureTemp(timeString, false),
					ws.term_color_mode > 0 ? ws.term_color_mode: ws.term_color);
		}
		// затем дата
		if(fl_run_allow && !fl_timeNotSync && screenIsFree && clockDate.isReady()) {
			uint32_t date_color = gs.show_date_color > 0 ? gs.show_date_color: gs.show_date_color0;
			if(gs.tiny_date) {
				if(gs.show_date_short & 1) printTinyText(dateCurrentTextShort(timeString, true), date_color);
				else  printTinyText(dateCurrentTextTinyFull(timeString), date_color, 1);
			} else initRString(gs.show_date_short & 1 ? dateCurrentTextShort(timeString): dateCurrentTextLong(timeString), date_color);
		}
	}

	// если всё уже показано, то вывести время
	if(!fl_demo && screenIsFree && clockTimer.isReady()) {
		if (gs.anim) saveBuffer();
		switch (gs.tiny_clock) {
			case FONT_BOLD: // толстый шрифт
			case FONT_BOLD2: // гибридный толстый
			case FONT_WIDE: // широкий
			case FONT_GOTHIC: // готический
				clockCurrentText(timeString, gs.t12h);
				changeDots(timeString);
				printMedium(timeString, gs.tiny_clock, 0);
				break;
			case FONT_HIGHT:
				clockCurrentText(timeString, gs.t12h);
				changeDots(timeString);
				printMedium(timeString, gs.tiny_clock, CLOCK_SHIFT);
				break;
			case FONT_NARROW: // узкий высокий
			case FONT_NARROW2: // узкий короткий
			case FONT_DIGIT: // цифровой
			case FONT_DIGIT2: // цифровой толстый
				clockTinyText(timeString, gs.t12h);
				printMedium(timeString, FONT_TINY, printMedium(timeString, gs.tiny_clock, 0) + 1, 8, 6);
				break;
			case FONT_TINY: // крошечный
				printMedium(clockTinyText(timeString, gs.t12h), FONT_TINY, 3, 8, 0, -2);
				break;
			default:
				clockCurrentText(timeString, gs.t12h);
				changeDots(timeString);
				initRString(timeString, gs.show_time_color > 0 ? gs.show_time_color: gs.show_time_color0, CLOCK_SHIFT);
				break;
		}
	}

	if(fl_demo) {
		if(demoTimer.isReady()) demo_tick();
	} else {
		if(scrollTimer.isReady()) display_tick();
	}
}

#ifdef ESP32
// Работа с сетью
void TaskWebCode( void * pvParameters ) {
	LOG(print, "TaskWeb running on core ");
	LOG(println, xPortGetCoreID());
	vTaskDelay(1);

	for(;;) {
		// эта задача должна обслуживать сеть
		network_pool();
		// обязательная пауза, чтобы задача смогла вернуть управление FreeRTOS, иначе будет срабатывать watchdog timer
		vTaskDelay(1);
	}
}
// Работа с будильником
void TaskAlarmCode( void * pvParameters ) {
	LOG(print, "TaskAlarm running on core ");
	LOG(println, xPortGetCoreID());
	vTaskDelay(1);

	for(;;) {
		// работа будильника. Будильнику много не надо, но dfPlayer...
		// если верить документации, то delay() это обёртка вокруг vTaskDelay(), то есть такая обработка не ускорит работу dfPlayer, но не будет тормозить другие функции
		alarms_pool();
		// обязательная пауза, чтобы задача смогла вернуть управление FreeRTOS, иначе будет срабатывать watchdog timer
		vTaskDelay(1);
	}
}
#endif


