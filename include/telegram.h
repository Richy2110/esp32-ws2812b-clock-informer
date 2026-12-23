#ifndef telegram_h
#define telegram_h

void init_telegram();
void setup_telegram();
void tb_network_reconnected();
void tb_tick();
void tb_send_msg(const char* text);
void tb_send_msg(const String& text);
void tb_send_reply(int64_t chatId, const String& text);
void tb_send_delayed();
bool tb_has_pending();

#endif