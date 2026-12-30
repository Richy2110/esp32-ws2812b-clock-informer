#ifndef main_traslation_h
#define main_traslation_h

const char PROGMEM T_disk_empty_en[] = "The disk is empty, upload files!";
const char PROGMEM T_disk_empty_ru[] = "Диск пустой, загрузите файлы!";
const char PROGMEM T_disk_empty_ua[] = "Диск порожній, завантажте файли!";
const char* PROGMEM txt_disk_empty[LANGUAGES] = {T_disk_empty_en, T_disk_empty_ru, T_disk_empty_ua};

const char PROGMEM T_disk_error_en[] = "Error connecting to the built-in disk!!!";
const char PROGMEM T_disk_error_ru[] = "Ошибка подключения встроенного диска!!!";
const char PROGMEM T_disk_error_ua[] = "Помилка підключення вбудованого диска!!!";
const char* PROGMEM txt_disk_error[LANGUAGES] = {T_disk_error_en, T_disk_error_ru, T_disk_error_ua};

const char PROGMEM T_nvram_error_en[] = "Couldn't find NVRAM";
const char PROGMEM T_nvram_error_ru[] = "NVRAM не найден.";
const char PROGMEM T_nvram_error_ua[] = "NVRAM не знайдено.";
const char* PROGMEM txt_nvram_error[LANGUAGES] = {T_nvram_error_en, T_nvram_error_ru, T_nvram_error_ua};

const char PROGMEM T_config_new_en[] = "Created a new configuration file.";
const char PROGMEM T_config_new_ru[] = "Создан новый файл конфигурации.";
const char PROGMEM T_config_new_ua[] = "Створено новий файл конфігурації.";
const char* PROGMEM txt_config_new[LANGUAGES] = {T_config_new_en, T_config_new_ru, T_config_new_ua};

const char PROGMEM T_alarms_new_en[] = "Created a new alarm list file.";
const char PROGMEM T_alarms_new_ru[] = "Создан новый файл списка будильников.";
const char PROGMEM T_alarms_new_ua[] = "Створено новий файл списку будильників.";
const char* PROGMEM txt_alarms_new[LANGUAGES] = {T_alarms_new_en, T_alarms_new_ru, T_alarms_new_ua};

const char PROGMEM T_texts_new_en[] = "Created a new text list file.";
const char PROGMEM T_texts_new_ru[] = "Создан новый файл списка строк.";
const char PROGMEM T_texts_new_ua[] = "Створено новий файл списку рядків.";
const char* PROGMEM txt_texts_new[LANGUAGES] = {T_texts_new_en, T_texts_new_ru, T_texts_new_ua};

const char PROGMEM T_security_new_en[] = "Created a new security file.";
const char PROGMEM T_security_new_ru[] = "Создан новый файл статуса охраны.";
const char PROGMEM T_security_new_ua[] = "Створено новий файл статусу охорони.";
const char* PROGMEM txt_security_new[LANGUAGES] = {T_security_new_en, T_security_new_ru, T_security_new_ua};

const char PROGMEM T_telegram_new_en[] = "Created a new telegram settings file.";
const char PROGMEM T_telegram_new_ru[] = "Создан новый файл настроек telegram.";
const char PROGMEM T_telegram_new_ua[] = "Створено новий файл налаштувань telegram.";
const char* PROGMEM txt_telegram_new[LANGUAGES] = {T_telegram_new_en, T_telegram_new_ru, T_telegram_new_ua};

const char PROGMEM T_quote_new_en[] = "Created a new quote settings file.";
const char PROGMEM T_quote_new_ru[] = "Создан новый файл настроек цитат.";
const char PROGMEM T_quote_new_ua[] = "Створено новий файл налаштувань цитат.";
const char* PROGMEM txt_quote_new[LANGUAGES] = {T_quote_new_en, T_quote_new_ru, T_quote_new_ua};

const char PROGMEM T_rtc_error_en[] = "Couldn't find RTC";
const char PROGMEM T_rtc_error_ru[] = "Не найден модуль RTC.";
const char PROGMEM T_rtc_error_ua[] = "Не знайдено модуль RTC.";
const char* PROGMEM txt_rtc_error[LANGUAGES] = {T_rtc_error_en, T_rtc_error_ru, T_rtc_error_ua};

const char PROGMEM T_rtc_init_en[] = "RTC init";
const char PROGMEM T_rtc_init_ru[] = "Модуль RTC инициализирован.";
const char PROGMEM T_rtc_init_ua[] = "Модуль RTC ініціалізований.";
const char* PROGMEM txt_rtc_init[LANGUAGES] = {T_rtc_init_en, T_rtc_init_ru, T_rtc_init_ua};

const char PROGMEM T_bmp_error_en[] = "Couldn't find BMP module";
const char PROGMEM T_bmp_error_ru[] = "Не найден модуль BMP.";
const char PROGMEM T_bmp_error_ua[] = "Не знайдено модуль BMP.";
const char* PROGMEM txt_bmp_error[LANGUAGES] = {T_bmp_error_en, T_bmp_error_ru, T_bmp_error_ua};

const char PROGMEM T_cuckoo_new_en[] = "Created a new cuckoo settings file.";
const char PROGMEM T_cuckoo_new_ru[] = "Создан новый файл настроек кукушки.";
const char PROGMEM T_cuckoo_new_ua[] = "Створено новий файл налаштувань зозулі.";
const char* PROGMEM txt_cuckoo_new[LANGUAGES] = {T_cuckoo_new_en, T_cuckoo_new_ru, T_cuckoo_new_ua};

const char PROGMEM T_weather_new_en[] = "Created a new weather settings file.";
const char PROGMEM T_weather_new_ru[] = "Создан новый файл настроек погоды.";
const char PROGMEM T_weather_new_ua[] = "Створено новий файл налаштувань погоди.";
const char* PROGMEM txt_weather_new[LANGUAGES] = {T_weather_new_en, T_weather_new_ru, T_weather_new_ua};

const char PROGMEM T_ftp_enable_en[] = "FTP server for file upload enabled. IP: %s";
const char PROGMEM T_ftp_enable_ru[] = "FTP для загрузки файлов включён IP: %s";
const char PROGMEM T_ftp_enable_ua[] = "FTP для завантаження файлів включений IP: %s";
const char* PROGMEM txt_ftp_enable[LANGUAGES] = {T_ftp_enable_en, T_ftp_enable_ru, T_ftp_enable_ua};

const char PROGMEM T_btn_menu_en[] = "1-Alert, alarm off 2-IP 3-WiFi";
const char PROGMEM T_btn_menu_ru[] = "1-Статус тревоги, отключение будильника 2-IP-адрес часов 3-Сброс WiFi";
const char PROGMEM T_btn_menu_ua[] = "1-Статус тривоги, відключення будильника 2-IP-адреса годинника 3-Скидання WiFi";
const char* PROGMEM txt_btn_menu[LANGUAGES] = {T_btn_menu_en, T_btn_menu_ru, T_btn_menu_ua};

const char PROGMEM T_alarm_stopped_en[] = "Alarm stopped";
const char PROGMEM T_alarm_stopped_ru[] = "Будильник отключен";
const char PROGMEM T_alarm_stopped_ua[] = "Будильник вимкнено";
const char* PROGMEM txt_alarm_stopped[LANGUAGES] = {T_alarm_stopped_en, T_alarm_stopped_ru, T_alarm_stopped_ua};

const char PROGMEM T_alert_on_en[] = "Alert";
const char PROGMEM T_alert_on_ru[] = "Тревога";
const char PROGMEM T_alert_on_ua[] = "Тривога";
const char* PROGMEM txt_alert_on[LANGUAGES] = {T_alert_on_en, T_alert_on_ru, T_alert_on_ua};

const char PROGMEM T_alert_off_en[] = "No alert";
const char PROGMEM T_alert_off_ru[] = "Нет тревоги";
const char PROGMEM T_alert_off_ua[] = "Немає тривоги";
const char* PROGMEM txt_alert_off[LANGUAGES] = {T_alert_off_en, T_alert_off_ru, T_alert_off_ua};

const char PROGMEM T_alert_disabled_en[] = "Alerts off";
const char PROGMEM T_alert_disabled_ru[] = "Тревога отключена";
const char PROGMEM T_alert_disabled_ua[] = "Тривога вимкнена";
const char* PROGMEM txt_alert_disabled[LANGUAGES] = {T_alert_disabled_en, T_alert_disabled_ru, T_alert_disabled_ua};

const char PROGMEM T_wifi_reset_prompt_en[] = "WiFi Reset? Press 2x";
const char PROGMEM T_wifi_reset_prompt_ru[] = "Сбросить настройки WiFi? Нажмите 2 раза!";
const char PROGMEM T_wifi_reset_prompt_ua[] = "Скидання налаштувань WiFi? Натисніть 2 рази!";
const char* PROGMEM txt_wifi_reset_prompt[LANGUAGES] = {T_wifi_reset_prompt_en, T_wifi_reset_prompt_ru, T_wifi_reset_prompt_ua};

const char PROGMEM T_wifi_reset_done_en[] = "WiFi Reset";
const char PROGMEM T_wifi_reset_done_ru[] = "Сброс WiFi";
const char PROGMEM T_wifi_reset_done_ua[] = "Скидання WiFi";
const char* PROGMEM txt_wifi_reset_done[LANGUAGES] = {T_wifi_reset_done_en, T_wifi_reset_done_ru, T_wifi_reset_done_ua};

const char PROGMEM T_wifi_reset_cancelled_en[] = "Cancelled";
const char PROGMEM T_wifi_reset_cancelled_ru[] = "Отменено";
const char PROGMEM T_wifi_reset_cancelled_ua[] = "Скасовано";
const char* PROGMEM txt_wifi_reset_cancelled[LANGUAGES] = {T_wifi_reset_cancelled_en, T_wifi_reset_cancelled_ru, T_wifi_reset_cancelled_ua};

const char PROGMEM T_sec_move_en[] = "Motion detected";
const char PROGMEM T_sec_move_ru[] = "Возможно движение";
const char PROGMEM T_sec_move_ua[] = "Можливий рух";
const char* PROGMEM txt_sec_move[LANGUAGES] = {T_sec_move_en, T_sec_move_ru, T_sec_move_ua};

const char PROGMEM T_sec_brightness_en[] = "Lighting changed: %i -> %i";
const char PROGMEM T_sec_brightness_ru[] = "Изменилось освещение: %i -> %i";
const char PROGMEM T_sec_brightness_ua[] = "Змінилося освітлення: %i -> %i";
const char* PROGMEM txt_sec_brightness[LANGUAGES] = {T_sec_brightness_en, T_sec_brightness_ru, T_sec_brightness_ua};

const char PROGMEM T_power_off_en[] = "🔴 %s <b>POWER OFF</b>\n\n⏱️ Power was on for: %s";
const char PROGMEM T_power_off_ru[] = "🔴 %s <b>ЭЛЕКТРИЧЕСТВО ОТКЛЮЧЕНО</b>\n\n⏱️ Электричество было: %s";
const char PROGMEM T_power_off_ua[] = "🔴 %s <b>СВІТЛО ВИМКНУЛИ</b>\n\n⏱️ Світло було: %s";
const char* PROGMEM txt_power_off[LANGUAGES] = {T_power_off_en, T_power_off_ru, T_power_off_ua};

const char PROGMEM T_power_on_en[] = "🟢 %s <b>POWER RESTORED</b>\n\n⏱️ Outage duration: %s";
const char PROGMEM T_power_on_ru[] = "🟢 %s <b>ЭЛЕКТРИЧЕСТВО ПОЯВИЛОСЬ</b>\n\n⏱️ Длительность отключения: %s";
const char PROGMEM T_power_on_ua[] = "🟢 %s <b>СВІТЛО З'ЯВИЛОСЯ</b>\n\n⏱️ Тривалість відключення: %s";
const char* PROGMEM txt_power_on[LANGUAGES] = {T_power_on_en, T_power_on_ru, T_power_on_ua};

const char PROGMEM T_power_duration_en[] = "%lud %02luh %02lum %02lus";
const char PROGMEM T_power_duration_ru[] = "%lu д. %02lu ч. %02lu мин. %02lu с.";
const char PROGMEM T_power_duration_ua[] = "%lu д. %02lu год. %02lu хв. %02lu с.";
const char* PROGMEM txt_power_duration[LANGUAGES] = {T_power_duration_en, T_power_duration_ru, T_power_duration_ua};

const char PROGMEM T_power_time_unknown_en[] = "time not synchronized";
const char PROGMEM T_power_time_unknown_ru[] = "время не синхронизировано";
const char PROGMEM T_power_time_unknown_ua[] = "час не синхронізовано";
const char* PROGMEM txt_power_time_unknown[LANGUAGES] = {T_power_time_unknown_en, T_power_time_unknown_ru, T_power_time_unknown_ua};

#endif