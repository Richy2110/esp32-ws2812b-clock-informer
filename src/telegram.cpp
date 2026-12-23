/*
	"охрана"
	информирование о срабатывании датчика движения
	работа с telegram
*/

#include <Arduino.h>
#include <TelegramESP.h>
#include <WiFiClient.h>
#ifdef ESP32
#include <HTTPClient.h>
#else // ESP8266
#include <ESP8266HTTPClient.h>
#endif
#include "defines.h"
#include "telegram.h"
#include "telegram_translation.h"
#include "settings.h"
#include "webClient.h"
#include "webClient_translation.h"
#include "weather_icons.h"
#include "ntp.h"
#include "barometer.h"
#include "dfplayer.h"
#include <StringConverters.h>

TelegramESP bot;

String telegramCallback(TResult& msg);
static String telegramHandle(TResult& msg);
bool fl_secretWanted = false;
time_t last_telegram = 0;
int8_t pinned = -1;
static uint8_t pollFailures = 0;
static const uint32_t TELEGRAM_POLL_RETRY_BASE = 15000UL;

int64_t parse_chat_id(const String& value) {
	char* end = nullptr;
	String normalized = value;
	normalized.trim();
	if (normalized.length() == 0) return 0;
	int64_t chatId = strtoll(normalized.c_str(), &end, 10);
	return end && *end == '\0' ? chatId : 0;
}

bool is_chat_in_list(const String& chats, int64_t chatId) {
	int pos = 0;
	while (pos < (int)chats.length()) {
		int separator = chats.indexOf(',', pos);
		String item = chats.substring(pos, separator < 0 ? chats.length() : separator);
		if (parse_chat_id(item) == chatId) return true;
		if (separator < 0) break;
		pos = separator + 1;
	}
	return false;
}

// Установка токена и списка подписанных чатов
void setup_telegram() {
	// bot.setChatID(bot.extractFirstNumber(ts.tb_chats)); // не нужно, так как передаётся при каждой отправке
	bot.client.stop();
	bot.setBotToken(ts.tb_token);
	pollFailures = 0;
}

// Инициализация бота
void init_telegram() {
	setup_telegram();
	bot.attachCallback(telegramCallback);
}

void tb_network_reconnected() {
	bot.client.stop();
	pollFailures = 0;
	last_telegram = 0;
	telegramTimer.setNext(100);
}

// Опрос телеграмм в ожидании команд для обработки
void tb_tick() {
	if (ts.tb_rate == 0) return;

	// проверка времени ускорения работы telegram
	if(last_telegram)
		if(getTimeU() - last_telegram > ts.tb_accelerate) {
			telegramTimer.setInterval(ts.tb_rate * 1000UL);
			last_telegram = 0;
		}
	// собственно сам запрос новых сообщений телеграм
	const int result = bot.checkMessage(true);
	if (result >= 0) {
		pollFailures = 0;
		return;
	}

	bot.client.stop();
	if (pollFailures < 8) pollFailures++;
	const uint32_t multiplier = 1UL << (pollFailures - 1);
	const uint32_t retryDelayCandidate = TELEGRAM_POLL_RETRY_BASE * multiplier;
	const uint32_t retryDelayLimit = static_cast<uint32_t>(ts.tb_ban) * 1000UL;
	const uint32_t retryDelay =
		retryDelayCandidate < retryDelayLimit ? retryDelayCandidate : retryDelayLimit;
	telegramTimer.setNext(retryDelay);
	LOG(printf_P, PSTR("Telegram polling error %d, retry in %lu ms\n"), result, retryDelay);
}

bool tb_real_send_message(int64_t chatId, const char* text) {
	bool hasRecipient = false;
	bool r = true;
	if (chatId) {
		return bot.sendMessage(chatId, text);
	}
	// Send alert and all-clear notifications to group chat
	int64_t groupChatId = parse_chat_id(ts.tb_group_chat);
	if (groupChatId) {
		hasRecipient = true;
		r = bot.sendMessage(groupChatId, text);
	}
	// Also send to private chats if configured
	if (ts.tb_chats.length() > 0) {
		hasRecipient = true;
		r = bot.sendMessageToAll(ts.tb_chats, text) && r;
	}
	const bool sent = hasRecipient && r;
	LOG(printf_P, PSTR("Send to telegram: %d\n"), sent);
	return sent;
}

#ifdef ESP32
// Для ESP32 отправка сообщений через очередь. Потому, что на этой платформе есть несколько потоков и надо все сообщения свести в один поток

// заведомо недостижимое число. В реальной жизни врядли будет занято больше одной ячейки
#define QUEUE_SIZE 20
static const uint32_t TELEGRAM_RETRY_DELAY = 5000UL;
static const uint32_t TELEGRAM_RETRY_DELAY_MAX = 60000UL;
struct TelegramQueuedMessage {
	int64_t chatId;
	char* text;
};
QueueHandle_t strQueue = xQueueCreate(QUEUE_SIZE, sizeof(TelegramQueuedMessage*));
static TelegramQueuedMessage* received = nullptr;
static uint8_t receivedFailures = 0;
static uint32_t retryAt = 0;

static void tb_queue_message(int64_t chatId, const char* text) {
	if (text == nullptr) return;

    size_t len = strlen(text) + 1;
    TelegramQueuedMessage* message = (TelegramQueuedMessage*)malloc(sizeof(TelegramQueuedMessage));
    if (message == nullptr) return;
    message->chatId = chatId;
    message->text = (char*)malloc(len);
    if (message->text == nullptr) {
		free(message);
		return;
	}
    strcpy(message->text, text);

    if (xQueueSend(strQueue, &message, 0) != pdPASS) {
        free(message->text);
        free(message);
		return;
    }
}

void tb_send_msg(const char* text) {
	tb_queue_message(0, text);
}

bool tb_has_pending() {
    return received != nullptr || uxQueueMessagesWaiting(strQueue) > 0;
}

// Отправка сообщений из очереди во все подписанные чаты телеграмм
void tb_send_delayed() {
	if (received == nullptr && xQueueReceive(strQueue, &received, 0) == pdPASS) {
    	receivedFailures = 0;
		retryAt = 0;
	}
	if (received == nullptr || (retryAt && millis() < retryAt)) return;

	if (tb_real_send_message(received->chatId, received->text)) {
		free(received->text);
		free(received);
		received = nullptr;
    	receivedFailures = 0;
		retryAt = 0;
		return;
	}
    receivedFailures++;
    const uint32_t delayMultiplier = receivedFailures < 4 ? (1UL << (receivedFailures - 1)) : 8UL;
    const uint32_t retryDelay = min(
    	TELEGRAM_RETRY_DELAY * delayMultiplier,
    	TELEGRAM_RETRY_DELAY_MAX);
    retryAt = millis() + retryDelay;
    LOG(printf_P, PSTR("Telegram retry %u in %lu ms (message retained)\n"),
    	(unsigned int)receivedFailures + 1, retryDelay);
}

#else
#define QUEUE_SIZE 8
static const uint32_t TELEGRAM_RETRY_DELAY = 5000UL;
static const uint32_t TELEGRAM_RETRY_DELAY_MAX = 60000UL;
struct TelegramQueuedMessage {
	int64_t chatId;
	String text;
};
static TelegramQueuedMessage telegramQueue[QUEUE_SIZE];
static uint8_t queueHead = 0;
static uint8_t queueCount = 0;
static uint8_t queueFailures = 0;
static uint32_t retryAt = 0;

static void tb_queue_message(int64_t chatId, const char* text) {
	if (text == nullptr) return;
	if (queueCount >= QUEUE_SIZE) {
		LOG(println, PSTR("Telegram queue is full"));
		return;
	}
	const uint8_t tail = (queueHead + queueCount) % QUEUE_SIZE;
	telegramQueue[tail].chatId = chatId;
	telegramQueue[tail].text = text;
	queueCount++;
}

void tb_send_msg(const char* text) {
	tb_queue_message(0, text);
}

bool tb_has_pending() {
	return queueCount > 0;
}

void tb_send_delayed() {
	if (queueCount == 0 || (retryAt && millis() < retryAt)) return;
	if (tb_real_send_message(telegramQueue[queueHead].chatId, telegramQueue[queueHead].text.c_str())) {
		telegramQueue[queueHead].text = "";
		telegramQueue[queueHead].chatId = 0;
		queueHead = (queueHead + 1) % QUEUE_SIZE;
		queueCount--;
		queueFailures = 0;
		retryAt = 0;
		return;
	}
	queueFailures++;
	const uint32_t delayMultiplier = queueFailures < 4 ? (1UL << (queueFailures - 1)) : 8UL;
	const uint32_t retryDelay = min(
		TELEGRAM_RETRY_DELAY * delayMultiplier,
		TELEGRAM_RETRY_DELAY_MAX);
	retryAt = millis() + retryDelay;
	LOG(printf_P, PSTR("Telegram retry %u in %lu ms (message retained)\n"),
		(unsigned int)queueFailures + 1, retryDelay);
}
#endif
// Отправка сообщений (постановка в очередь)
void tb_send_msg(const String& text) {
	tb_send_msg(text.c_str());
}

void tb_send_reply(int64_t chatId, const String& text) {
	tb_queue_message(chatId, text.c_str());
}

// Обработка входящего сообщения телеграмм
String telegramCallback(TResult& msg) {
	String reply = telegramHandle(msg);
	if (reply.length() > 0) tb_send_reply(msg.chatId, reply);
	return "";
}

static String telegramHandle(TResult& msg) {
	char buf[100];

	// выводим ID чата, имя юзера и текст сообщения
	LOG(printf_P, PSTR("From telegram:%lld;%s;%lld;%s.\n"), msg.chatId, msg.from.c_str(), msg.messageId, msg.text.c_str());

	if(ts.tb_rate > ts.tb_accelerated)
		telegramTimer.setInterval(1000U * ts.tb_accelerated);
	last_telegram = getTimeU();

	String original = msg.text;
	msg.text.trim();

	// Игнорируем сообщения из групп, только обрабатываем приватные чаты
	// В Telegram приватные чаты имеют положительный ID, группы - отрицательный
	// Однако позволяем команды /status и /weather из групп
	if (msg.chatId < 0) {
		msg.text.toLowerCase();
		if (!(bot.is_command(msg.text, F("status")) || bot.is_command(msg.text, F("weather")) || msg.text == F("weather"))) {
			LOG(printf_P, PSTR("Message from group/channel %lld ignored (only /status and /weather allowed)\n"), msg.chatId);
			return F("");
		}
	}

	bool fl_start = false;
	if(fl_secretWanted) {
		fl_secretWanted = false;
		if(msg.text == ts.tb_secret) {
			bot.deleteMessages(msg.chatId, {msg.messageId-1, msg.messageId});
			if(ts.tb_chats.length()>0) ts.tb_chats += ",";
			ts.tb_chats += String(msg.chatId);
			save_config_telegram();
			return txt_TB_welcome[gs.language];// F("Добро пожаловать!");
		} else {
			bot.deleteMessages(msg.chatId, {msg.messageId-1, msg.messageId});
			return txt_TB_error[gs.language];// F("Ошибка!");
		}
		fl_start = true;
	}

	msg.text.toLowerCase();

	// проверка авторизован ли этот чат
	bool fl_auth = bot.isWhitelisted(msg.chatId, ts.tb_chats);

	// функции доступные только для авторизированных
	if(fl_auth) {

		// альтернативный способ закрепления датчика
		if (msg.text[0] == '/' && isDigit(msg.text[1])) {
			String n = String(F("pin ")) + msg.text.substring(1);
			msg.text = n;
			LOG(println, String(F("rewrite to: ")) + msg.text);
		}

		// закрепление номера датчика
		if (bot.is_command(msg.text, F("pin"))) {
			int n = constrain(msg.text.substring(msg.text.lastIndexOf(" ")).toInt(), 0, MAX_SENSORS-1);
			if (sensor[n].registered >= getTimeU() - ts.sensor_timeout*60) {
				pinned = n;
				tb_send_msg(String(F("Pinned ")) + String(pinned) + String(F("[MENU]Unpin\tHelp")));
				return F("");
			} else {
				tb_send_msg(F("format:\npin n\nn=0..9"));
				return F("");
			}
		}

		// добавление номера датчика, если он закреплён
		if (pinned >= 0 && (! isDigit(msg.text[0] || msg.text.indexOf("*") > 0 ))) {
			String n = String(pinned) + " " + msg.text;
			msg.text = n;
			LOG(println, String(F("rewrite to: ")) + msg.text);
		}

		// открепить датчик
		if (bot.is_command(msg.text, F("unpin")) || msg.text == "/") {
			pinned = -1;
			msg.text = F("menu");
		}

		if (bot.is_command(msg.text, F("last"))) {
			// ограничение в 48 строк лога из-за ограничение на стек в 2кб. (48*40=1920 + переменные)
			tb_send_msg(read_log_file(constrain(msg.text.substring(msg.text.lastIndexOf(" ")).toInt(), 1, 48)));
			return F("");
		}
		if (bot.is_command(msg.text, F("uptime"))) {
			tb_send_msg(getUptime(buf));
			return F("");
		}
		if (bot.is_command(msg.text, F("on"))) {
			if(!sec_enable) {
				sec_enable = 1;
				save_log_file(SEC_TEXT_ENABLE);
				save_config_security();
			}
			return txt_TB_send_enabled[gs.language];
		}
		if (bot.is_command(msg.text, F("off"))) {
			if(sec_enable) {
				sec_enable = 0;
				save_log_file(SEC_TEXT_DISABLE);
				save_config_security();
			}
			return F("Отсылка сообщений отключена.");
		}
		if (isDigit(msg.text[0])) {
			// запрос внешнего датчика
			int8_t n = constrain(msg.text.toInt(), 0, MAX_SENSORS-1);
			if(sensor[n].registered >= getTimeU() - ts.sensor_timeout*60) {
				String url = String(F("http://")) + sensor[n].ip.toString() + String(F("/api?pin=")) + ts.pin_code + "&";
				int pos = 1;
				int len = msg.text.length();
				if(len<2) {
					url += F("help");
				} else {
					for(; pos<len; pos++)
						if(msg.text.charAt(pos) != ' ') break;
					int pos2 = msg.text.indexOf("=");
					bool fl_free_cmd = msg.text.indexOf(' ',pos) > 0 || msg.text.indexOf('*',pos) > 0;
					if (!fl_free_cmd && pos2>0) {
						url += msg.text.substring(pos,pos2+1);
						if(pos2+1 < len)
							url += StringConverters::urlEncode(msg.text.substring(pos2+1), true);
					} else {
						if (fl_free_cmd || msg.text[pos] == '/')
							url += F("cmd=");
						url += StringConverters::urlEncode(msg.text.substring(pos));
						if (msg.text[pos] != '/')
							url += "=";
					}
				}
				LOG(println, url);
				WiFiClient client;
				HTTPClient html;
				html.begin(client, url.c_str());
				int httpResponseCode = html.GET();
				String res;
				if (httpResponseCode == 200) {
					// ответ от датчика запихивается сразу в telegram, обработку делает ArduinoJson
					res = sensor[n].hostname + "\n" + html.getString();
				} else {
					res = sensor[n].hostname + " error: " + String(httpResponseCode);
				}
		        // Free resources
		        html.end();
				tb_send_msg(res);
				return F("");
			} else {
				tb_send_msg(F("датчик неактивен"));
				return F("");
			}
		}
		if (bot.is_command(msg.text, "show") || bot.is_command(msg.text, "send")) {
			// будет конкурировать со строкой отправленой напрямую через сайт
			messages[MESSAGE_WEB].count = ts.rcount;
			messages[MESSAGE_WEB].timer.setInterval(1000UL * ts.rint);
			messages[MESSAGE_WEB].timer.setNext(10); // подвинуть начало показа, чтобы сразу
			messages[MESSAGE_WEB].color = ts.color_mode > 0 ? ts.color_mode: ts.color;
			if (ts.melody) {
				mp3_disableLoopAll();
				mp3_disableLoop();
				mp3_volume(ts.volume);
				mp3_play(ts.melody);
			}
			int pos = original.indexOf(" ");
			if (pos>0) {
				String to_show = original.substring(pos+1);
				messages[MESSAGE_WEB].text = to_show;
				tb_send_msg(String(txt_TB_shown[gs.language]) + to_show);
				return F("");
			} else {
				tb_send_msg(txt_TB_nothing_to_show[gs.language]);
				return F("");
			}
		}
#ifdef SRX
		if (bot.is_command(msg.text, "play")) {
			int pos = msg.text.lastIndexOf(" ");
			if (pos>0) {
				int track = msg.text.substring(pos+1).toInt();
				mp3_stop(); // остановить то, что сейчас играет
				if (track > 0 && track <= mp3_all) {
					mp3_play(track);
					tb_send_msg(String(F("play track: ")) + String(track));
					return F("");
				} else if (track == 0) {
					mp3_stop();
					tb_send_msg(txt_TB_play_stopped[gs.language]);
					return F("");
				} else {
					tb_send_msg(txt_TB_wrong_track[gs.language]);
					return F("");
				}
			} else {
				tb_send_msg(txt_TB_track_not_specified[gs.language]);
				return F("");
			}
		}
		if (bot.is_command(msg.text, "volume")) {
			int pos = msg.text.lastIndexOf(" ");
			if (pos>0) {
				int vol = constrain(msg.text.substring(pos+1).toInt(), 0, 15);
				mp3_volume(vol);
				tb_send_msg(String(txt_TB_volume_set_to[gs.language]) + String(vol));
				return F("");
			} else {
				tb_send_msg(txt_TB_volume_not_specified[gs.language]);
				return F("");
			}
		}
#endif
		if (bot.is_command(msg.text, F("logout"))) {
			int pos1 = ts.tb_chats.indexOf(String(msg.chatId));
			if(pos1<0) {
				return F("error");
			}
			int pos2 = ts.tb_chats.indexOf(",", pos1);
			if(pos1>0) pos1--;
			String nt = ts.tb_chats.substring(0,pos1);
			if(pos2>0) nt = ts.tb_chats.substring(pos2);
			ts.tb_chats = nt;
			save_config_telegram();
			fl_start = true;
			fl_auth = false;
			return F("Вышли...");
		}
	} else { // конец команд для авторизированных, дальше команды доступные всем
 		if (bot.is_command(msg.text, F("login"))) {
			fl_secretWanted = true;
			return F("Пароль доступа?");
		}
	}
	// Команды доступные для всех (включая группы)
	if (bot.is_command(msg.text, F("status"))) {
		sprintf_P(buf, txt_TB_status[gs.language],
			sec_enable?F("On"):F("Off"),
			fl_5v?F("+5V"):F("battery"),
			analogRead(PIN_PHOTO_SENSOR), led_brightness);
		String sensors = buf;
#if USE_I2C == 1
		sensors += String(F("\n")) + currentPressureTemp(buf);
#endif
		// Статус тривоги з усіма активними типами небезпеки
		sensors += F("\n");
		if (!aas.enable) {
			sensors += txt_TB_alert_disabled[gs.language];
		} else if (aas.state) {
			sensors += txt_TB_alert_active[gs.language];
			String threats = airAlertThreatsText(airAlertCurrentFlags());
			if (threats.length()) {
				sensors += F(":\n");
				sensors += threats;
			}
		} else {
			sensors += txt_TB_alert_inactive[gs.language];
		}
		for(uint8_t i=0; i<MAX_SENSORS; i++) {
			if(sensor[i].registered >= getTimeU() - ts.sensor_timeout*60) {
				sensors += "\n/" + String(i) + " " + sensor[i].hostname;
			}
		}
		return sensors;
	}
	if (bot.is_command(msg.text, F("weather")) || msg.text == F("weather")) {
		if (!ws.weather) {
			return String(txt_TB_weather_not_available[gs.language]);
		}
		char txt[1536];
		char* pos = txt;
		// Поточна погода
		pos += sprintf_P(pos, PSTR("*Погода:*\n"));
		if (ws.weather_icon) {
			pos += sprintf_P(pos, PSTR("%s "), utf8_to_str(weather_icon_code(wd.weather_code)));
		}
		if (ws.temperature) {
			pos += add_temperature(pos, wd.temperature);
			pos += sprintf_P(pos, PSTR(" "));
		}
		if (ws.humidity) pos += sprintf_P(pos, PSTR("💧 %u%% "), wd.humidity);
		if (ws.pressure) {
			pos += add_pressure(pos, wd.pressure);
			pos += sprintf_P(pos, PSTR(" "));
		}
		if (ws.wind_speed && wd.wind_speed >= 2) {
			pos += sprintf_P(pos, PSTR("💨 "));
			pos += add_speed(pos, wd.wind_speed, !ws.wind_gusts);
		}
		// Прогноз
		if (ws.forecast_days > 0) {
			pos += sprintf_P(pos, PSTR("\n\n*Прогноз:*"));
			for(uint8_t i=0; i<ws.forecast_days; i++) {
				pos += sprintf_P(pos, PSTR("\n*%s:*"), txt_ForecastDay[i][gs.language]);
				if (ws.weather_iconF) {
					pos += sprintf_P(pos, PSTR(" %s"), utf8_to_str(weather_icon_code(fd[i].weather_code)));
				}
				if (ws.temperatureF) {
					pos += sprintf_P(pos, PSTR(" "));
					pos += add_temperature(pos, fd[i].temperature_min, false, false);
					pos += sprintf_P(pos, PSTR("…"));
					pos += add_temperature(pos, fd[i].temperature_max, true, false);
				}
				if (ws.wind_speedF && fd[i].wind_speed >= 2) {
					pos += sprintf_P(pos, PSTR(" 💨 "));
					pos += add_speed(pos, fd[i].wind_speed, false);
				}
			}
		}
		return String(txt);
	}
	if (fl_start || bot.is_command(msg.text, F("start")) || bot.is_command(msg.text, F("menu"))) {
		// показать юзер меню (\t - горизонтальное разделение кнопок, \n - вертикальное
  		// (текст сообщения, кнопки)
		if(fl_auth)	return String(txt_TB_help_if[gs.language]) + F("[MENU]On\tOff\tStatus\tChatID\nLogout\tUptime\tLast 20\tWeather\tHelp");
		else return String(txt_TB_help_if[gs.language]) + F("[MENU]Login\tAbout\tChatID");
	}
	if (bot.is_command(msg.text, F("stop"))) {
		// убрать меню
		return F("start - open menu[MENU]");
	}
	if (bot.is_command(msg.text, F("chatid"))) {
		return String(msg.chatId);
	}
	if (bot.is_command(msg.text, F("about"))) {
		return txt_TB_about[gs.language];
	}
	if (bot.is_command(msg.text, F("help"))) {
		return txt_TB_help[gs.language];
	}
	return txt_TB_dont_understand[gs.language];
}
