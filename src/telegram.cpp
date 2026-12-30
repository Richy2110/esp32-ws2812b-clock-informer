/*
	"охрана"
	информирование о срабатывании датчика движения
	работа с telegram
*/

#include <Arduino.h>
#include <AsyncTelegramAPI.h>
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
#include "asyncHTTP_global.h"
#include <StringConverters.h>

AsyncTelegramAPI bot;

String telegramCallback(TResult& msg);
bool fl_secretWanted = false;
int8_t pinned = -1;
static uint8_t pollFailures = 0;
static const uint32_t TELEGRAM_POLL_RETRY_BASE_SEC = 15UL;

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

// Установка токена и режимов опроса
void setup_telegram() {
	bot.setBotToken(ts.tb_token);
	if (ts.tb_rate == 0) {
		bot.setInterval(0);
	} else {
		bot.setInteractiveWindow(ts.tb_accelerate, ts.tb_accelerated, ts.tb_rate);
		bot.triggerInteractive();
	}
	pollFailures = 0;
	bot.setNext(0);
}

// Инициализация бота
void init_telegram() {
	setup_telegram();
	bot.attachCallback(telegramCallback);
	bot.start();
}

void tb_network_reconnected() {
	pollFailures = 0;
	bot.setNext(0);
}

// Опрос телеграмм и обработка очереди отправки
void tb_tick() {
	const int result = bot.checkMessage();
	if (result >= 0) {
		if (bot.getLastError() == TG_OK) pollFailures = 0;
		return;
	}

	// Не ставим бан на отсутствие Wi-Fi или невалидный/пустой токен
	if (result == TG_ERR_NO_WIFI || result == TG_ERR_NO_TOKEN) {
		return;
	}

	if (pollFailures < 8) pollFailures++;
	const uint32_t multiplier = 1UL << (pollFailures - 1);
	const uint32_t retryDelayCandidate = TELEGRAM_POLL_RETRY_BASE_SEC * multiplier;
	const uint32_t retryDelayLimit = ts.tb_ban > 0 ? (uint32_t)ts.tb_ban : TELEGRAM_BAN;
	const uint32_t retryDelay =
		retryDelayCandidate < retryDelayLimit ? retryDelayCandidate : retryDelayLimit;
	bot.setNext(retryDelay);
	LOG(printf_P, PSTR("Telegram error %d (%s), retry in %lu s\n"),
		result, String(bot.getErrorText(result)).c_str(), (unsigned long)retryDelay);
}

// Отправка оповещений (постановка в асинхронную очередь AsyncTelegramAPI)
void tb_send_msg(const char* text) {
	if (text == nullptr || !*text) return;

	// Срочное уведомление не должно ждать окончания паузы после ошибки опроса
	if (bot.isPaused()) {
		pollFailures = 0;
		bot.setNext(0);
	}

	bool hasRecipient = false;
	bool ok = true;

	// Отправка уведомлений в групповой чат (если задан)
	const int64_t groupChatId = parse_chat_id(ts.tb_group_chat);
	if (groupChatId) {
		hasRecipient = true;
		ok = bot.sendMessage(groupChatId, text);
	}

	// Отправка в личные чаты (без дублирования, если groupChatId указан и там)
	if (ts.tb_chats.length() > 0) {
		if (groupChatId && is_chat_in_list(ts.tb_chats, groupChatId)) {
			int pos = 0;
			while (pos < (int)ts.tb_chats.length()) {
				int separator = ts.tb_chats.indexOf(',', pos);
				String item = ts.tb_chats.substring(pos, separator < 0 ? ts.tb_chats.length() : separator);
				int64_t id = parse_chat_id(item);
				if (id && id != groupChatId) {
					hasRecipient = true;
					ok = bot.sendMessage(id, text) && ok;
				}
				if (separator < 0) break;
				pos = separator + 1;
			}
		} else {
			hasRecipient = true;
			ok = bot.sendMessageToAll(ts.tb_chats, text) && ok;
		}
	}

	LOG(printf_P, PSTR("Send to telegram: %d\n"), hasRecipient && ok);
}

void tb_send_msg(const String& text) {
	tb_send_msg(text.c_str());
}

// Обработка входящего сообщения телеграмм
String telegramCallback(TResult& msg) {
	char buf[256];

	// выводим ID чата, имя юзера и текст сообщения
	LOG(printf_P, PSTR("From telegram:%lld;%s;%lld;%s.\n"), msg.chatId, msg.from.c_str(), msg.messageId, msg.text.c_str());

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

		// открепить датчик
		if (bot.is_command(msg.text, F("unpin")) || msg.text == "/") {
			pinned = -1;
			msg.text = F("menu");
		} else

		// закрепление номера датчика
		if (bot.is_command(msg.text, F("pin"))) {
			int n = constrain(msg.text.substring(msg.text.lastIndexOf(" ")).toInt(), 0, MAX_SENSORS-1);
			if (sensor[n].registered >= getTimeU() - ts.sensor_timeout*60) {
				pinned = n;
				return String(F("Pinned ")) + String(pinned) + String(F("[MENU]Unpin\tHelp"));
			} else {
				return F("format:\npin n\nn=0..9");
			}
		}

		// добавление номера датчика, если он закреплён
		if (pinned >= 0 && (! isDigit(msg.text[0] || msg.text.indexOf("*") > 0 ))) {
			String n = String(pinned) + " " + msg.text;
			msg.text = n;
			LOG(println, String(F("rewrite to: ")) + msg.text);
		}

		if (bot.is_command(msg.text, F("last"))) {
			// ограничение в 48 строк лога из-за ограничение на стек в 2кб. (48*40=1920 + переменные)
			return read_log_file(constrain(msg.text.substring(msg.text.lastIndexOf(" ")).toInt(), 1, 48));
		}
		if (bot.is_command(msg.text, F("uptime"))) {
			return getUptime(buf);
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
			return txt_TB_send_disabled[gs.language];
		}
		if (isDigit(msg.text[0])) {
			// запрос внешнего датчика (асинхронно через AsyncHTTP)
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
				int64_t c_id = msg.chatId;
				int64_t t_id = msg.threadId;
				httpClient.get(url, [c_id, t_id, n](AsyncHttpResponse& res) {
					String answer = res.isSuccess() ?
						sensor[n].hostname + "\n" + res.body :
						sensor[n].hostname + " error: " + res.errorString();
					bot.sendMessage(c_id, answer, t_id);
				});
				return F("");
			} else {
				return txt_TB_sensor_inactive[gs.language];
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
				return String(txt_TB_shown[gs.language]) + to_show;
			} else {
				return txt_TB_nothing_to_show[gs.language];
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
					return String(txt_TB_played[gs.language]) + String(track);
				} else if (track == 0) {
					mp3_stop();
					return txt_TB_play_stopped[gs.language];
				} else {
					return txt_TB_wrong_track[gs.language];
				}
			} else {
				return txt_TB_track_not_specified[gs.language];
			}
		}
		if (bot.is_command(msg.text, "volume")) {
			int pos = msg.text.lastIndexOf(" ");
			if (pos>0) {
				int vol = constrain(msg.text.substring(pos+1).toInt(), 0, 15);
				mp3_volume(vol);
				return String(txt_TB_volume_set_to[gs.language]) + String(vol);
			} else {
				return txt_TB_volume_not_specified[gs.language];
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
			return txt_TB_logged_out[gs.language];
		}
	} else { // конец команд для авторизированных, дальше команды доступные всем
 		if (bot.is_command(msg.text, F("login"))) {
			fl_secretWanted = true;
			return txt_TB_password_prompt[gs.language];
		}
	}
	// Команды доступные для всех (включая группы)
	if (bot.is_command(msg.text, F("status"))) {
		const char* powerStatus = fl_5v ? (const char*)pgm_read_ptr(&txt_TB_power_present[gs.language]) : (const char*)pgm_read_ptr(&txt_TB_power_missing[gs.language]);
		sprintf_P(buf, txt_TB_status[gs.language],
			powerStatus,
			sec_enable?F("On"):F("Off"),
			analogRead(PIN_PHOTO_SENSOR), led_brightness);
		String sensors = buf;
#if USE_I2C == 1
		char buf2[64];
		sensors += String(F("\n🏠 ")) + currentPressureTemp(buf2);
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
				sensors += "\n🏠 /" + String(i) + " " + sensor[i].hostname;
			}
		}
		return sensors;
	}
	if (bot.is_command(msg.text, F("weather")) || msg.text == F("weather")) {
		if (!ws.weather) {
			return String(txt_TB_weather_not_available[gs.language]);
		}
		String out;
		out.reserve(512);
		char part[64];
		// Поточна погода
		out += txt_TB_weather_header[gs.language];
		if (ws.weather_icon) {
			out += utf8_to_str(weather_icon_code(wd.weather_code));
			out += ' ';
		}
		if (ws.temperature) {
			add_temperature(part, wd.temperature);
			out += part;
			out += ' ';
		}
		if (ws.humidity) {
			sprintf_P(part, PSTR("💧 %u%% "), wd.humidity);
			out += part;
		}
		if (ws.pressure) {
			add_pressure(part, wd.pressure);
			out += part;
			out += ' ';
		}
		if (ws.wind_speed && wd.wind_speed >= 2) {
			out += F("💨 ");
			add_speed(part, wd.wind_speed, !ws.wind_gusts);
			out += part;
		}
		// Прогноз
		if (ws.forecast_days > 0) {
			out += txt_TB_forecast_header[gs.language];
			for(uint8_t i=0; i<ws.forecast_days; i++) {
				sprintf_P(part, PSTR("\n*%s:*"), txt_ForecastDay[i][gs.language]);
				out += part;
				if (ws.weather_iconF) {
					out += ' ';
					out += utf8_to_str(weather_icon_code(fd[i].weather_code));
				}
				if (ws.temperatureF) {
					out += ' ';
					add_temperature(part, fd[i].temperature_min, false, false);
					out += part;
					out += F("…");
					add_temperature(part, fd[i].temperature_max, true, false);
					out += part;
				}
				if (ws.wind_speedF && fd[i].wind_speed >= 2) {
					out += F(" 💨 ");
					add_speed(part, fd[i].wind_speed, false);
					out += part;
				}
			}
		}
		return out;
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
