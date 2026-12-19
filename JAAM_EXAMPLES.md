# Приклади використання JAAM регіональної системи тривог

## 1. Базовий приклад: Перевірка стану тривоги регіону

```cpp
// Перевіримо, чи м. Київ (ID 31) має повітряну тривогу
#include "jaam_regions.h"
#include "webClient.h"

void check_kyiv_alert() {
    uint16_t flags = airAlertRegionStateGetFlags(31);  // м. Київ
    
    if (flags == 0) {
        Serial.println("Тривоги в м. Києві немає");
        return;
    }
    
    // Перевіряємо біти прапорців
    if (flags & (1 << 0)) {
        Serial.println("ПОВІТРЯНА ТРИВОГА!");
    }
    
    if (flags & (1 << 12)) {
        Serial.println("Червоний рівень");
    } else if (flags & (1 << 11)) {
        Serial.println("Жовтий рівень");
    }
    
    // Перевіряємо інші типи загроз
    if (flags & (1 << 1)) Serial.println("Артилерійська небезпека");
    if (flags & (1 << 2)) Serial.println("Вуличні бої");
    if (flags & (1 << 5)) Serial.println("Дронова загроза");
    if (flags & (1 << 6)) Serial.println("Ракетна загроза");
    if (flags & (1 << 8)) Serial.println("Балістична ракета");
}
```

## 2. Пошук регіону за назвою

```cpp
#include "jaam_regions.h"

void find_region_example() {
    // Пошук за ID
    const JaamRegion* region = jaam_find_region_by_id(31);
    if (region) {
        Serial.print("Знайдено регіон: ");
        Serial.println(region->ua_name);  // "м. Київ"
    }
    
    // Пошук за назвою
    const JaamRegion* region2 = jaam_find_region_by_name("Львівська");
    if (region2) {
        Serial.print("ID регіону: ");
        Serial.println(region2->id);  // 27
        Serial.print("Батьківська область: ");
        Serial.println(region2->parent_id);  // 0
    }
}
```

## 3. Отримання назви регіону залежно від мови

```cpp
#include "jaam_regions.h"

void language_example() {
    uint16_t region_id = 31;  // м. Київ
    
    // Англійська мова (gs.language == 0)
    Serial.println(jaam_get_region_name(region_id, 0));  // "Kyiv city"
    
    // Російська мова (gs.language == 1)
    Serial.println(jaam_get_region_name(region_id, 1));  // "г. Киев"
    
    // Українська мова (gs.language == 2)
    Serial.println(jaam_get_region_name(region_id, 2));  // "м. Київ"
}
```

## 4. Навігація за батьківськими регіонами

```cpp
#include "jaam_regions.h"

void parent_child_example() {
    // м. Київ (ID 31) має батьківський регіон Київська область (ID 14)
    const JaamRegion* kyiv_city = jaam_find_region_by_id(31);
    Serial.print("Батьківський регіон: ");
    Serial.println(kyiv_city->parent_id);  // 14
    
    // Знайдемо батьківський регіон
    const JaamRegion* kyiv_oblast = jaam_find_region_by_id(14);
    Serial.println(kyiv_oblast->ua_name);  // "Київська"
}
```

## 5. Всі активні регіони та їх стану

```cpp
#include "jaam_regions.h"
#include "webClient.h"

void list_all_active_regions() {
    uint8_t count = airAlertRegionStateGetCount();
    
    Serial.print("Активних регіонів зі змінами: ");
    Serial.println(count);
    
    // Доступ до статичного масиву jaamRegionStates
    // (він оголошений як static у webClient.cpp, тому використовуємо функції)
    
    for (uint8_t i = 0; i < count; i++) {
        // Якщо потребується доступ до даних через API
        // можна використовувати функції для кожного регіону
        Serial.print("Регіон: ");
        Serial.println(jaam_get_region_name(31, 2));
    }
}
```

## 6. Розпізнавання нових тривог

```cpp
#include "webClient.h"

void detect_new_alerts() {
    // Функція повертає true, якщо регіон змінив стан в останні 10 сек
    
    if (airAlertRegionStateChanged(31)) {  // м. Київ
        Serial.println("М. Київ: щойно сталась зміна в тривозі!");
        
        uint16_t flags = airAlertRegionStateGetFlags(31);
        if (flags > 0) {
            Serial.println("Тривога ВКЛ");
        } else {
            Serial.println("Тривога ВИМКНУТА");
        }
    }
}
```

## 7. JSON запит до веб-сервера годинника

```bash
# Отримати всі доступні регіони з поточним станом тривог
curl -X GET "http://<IP>/airalert_regions_list"
```

Відповідь:
```json
{
  "regions": [
    {
      "id": 31,
      "name_ua": "м. Київ",
      "name_ru": "г. Киев",
      "name_en": "Kyiv city",
      "parent_id": 14,
      "alert": 1,
      "flags": 2049
    },
    {
      "id": 14,
      "name_ua": "Київська",
      "name_ru": "Киевская",
      "name_en": "Kyiv",
      "parent_id": 0
    },
    ...
  ]
}
```

## 8. Розпарсення прапорців тривог

```cpp
#include "jaam_regions.h"

struct AlertType {
    const char* name;
    uint8_t bit;
};

static const AlertType ALERT_TYPES[] = {
    {"Повітряна тривога", 0},
    {"Артилерійська небезпека", 1},
    {"Вуличні бої", 2},
    {"Хімічна небезпека", 3},
    {"Ядерна небезпека", 4},
    {"Дрон", 5},
    {"Ракета", 6},
    {"КАБ", 7},
    {"Балістична ракета", 8},
    {"Вибухи", 9},
    {"Розвідувальний дрон", 10},
};

void display_all_threats(uint16_t flags) {
    for (auto& threat : ALERT_TYPES) {
        if (flags & (1 << threat.bit)) {
            Serial.print("⚠ ");
            Serial.println(threat.name);
        }
    }
}
```

## 9. Отримання дати/часу останньої зміни регіону

```cpp
#include "webClient.h"

// Для дополнительного отслеживания нужно расширить структуру
// Текущая реализация має: region_id, flags, last_update

void check_last_update() {
    // Прямой доступ до масива (если реализован публичный API)
    // extern struct { 
    //     uint16_t region_id;
    //     uint16_t flags;
    //     uint32_t last_update;
    // } jaamRegionStates[];
    
    // Поки що використовуємо функції
    uint16_t flags = airAlertRegionStateGetFlags(31);
    if (flags > 0) {
        // Регіон активний, останьої змінений < 10 сек
    }
}
```

## 10. Інтеграція з дисплеєм WS2812B

```cpp
#include "jaam_regions.h"
#include "webClient.h"

void update_display_by_alerts() {
    uint8_t count = airAlertRegionStateGetCount();
    
    if (count == 0) {
        // Немає активних тривог - показуємо зелений колір
        fill_solid(leds, NUM_LEDS, CRGB::Green);
    } else if (count == 1) {
        // Одна область з тривогою - жовтий
        fill_solid(leds, NUM_LEDS, CRGB::Yellow);
    } else if (count >= 2) {
        // Кілька областей - червоний
        fill_solid(leds, NUM_LEDS, CRGB::Red);
    }
    
    // Перевіримо, чи є червоний рівень
    uint16_t flags = airAlertRegionStateGetFlags(31);
    if (flags & (1 << 12)) {  // Червоний рівень
        fill_solid(leds, NUM_LEDS, CRGB::Red);
    }
    
    FastLED.show();
}
```

## 11. Відстеження змін у реальному часі

```cpp
#include "webClient.h"

uint32_t last_state_check = 0;

void monitor_alerts_loop() {
    // Перевіряємо кожні 500 мс
    if (millis() - last_state_check < 500) return;
    last_state_check = millis();
    
    // Викликаємо WebSocket loop для отримання нових повідомлень
    airAlertWebsocketLoop();
    
    // Перевіримо м. Київ
    if (airAlertRegionStateChanged(31)) {
        uint16_t flags = airAlertRegionStateGetFlags(31);
        
        if (flags & (1 << 0)) {
            Serial.println("🔴 НОВИЙ СИГНАЛ: Повітряна тривога м. Київ!");
            // Звернімо мелодію, мерехнемо вогні тощо
            play_alert_sound();
            flash_leds();
        }
    }
}
```

## 12. Експорт даних у JSON для веб-інтерфейсу

```cpp
#include "webClient.h"
#include <ArduinoJson.h>

void export_regions_to_json(String& output) {
    JsonDocument doc;
    JsonArray regions = doc["regions"].to<JsonArray>();
    
    // Перебираємо JAAM_REGIONS
    for (uint16_t i = 0; i < JAAM_REGIONS_COUNT; i++) {
        JsonObject region = regions.createNestedObject();
        region["id"] = pgm_read_word(&JAAM_REGIONS[i].id);
        region["name_ua"] = JAAM_REGIONS[i].ua_name;
        region["name_ru"] = JAAM_REGIONS[i].ru_name;
        region["name_en"] = JAAM_REGIONS[i].en_name;
        
        uint16_t flags = airAlertRegionStateGetFlags(pgm_read_word(&JAAM_REGIONS[i].id));
        if (flags != 0) {
            region["alert"] = 1;
            region["flags"] = flags;
            region["level"] = (flags & (1 << 12)) ? "red" : "yellow";
        }
    }
    
    serializeJson(doc, output);
}
```

## Констанкти для зручної роботи

```cpp
// Якщо хочете додати константи в код:
#define JAAM_KYIV_CITY 31
#define JAAM_KYIV_OBLAST 14
#define JAAM_LVIV 27
#define JAAM_KHARKIV 22
#define JAAM_LVIV 27

// Біти прапорців
#define JAAM_FLAG_AIR_ALERT (1 << 0)
#define JAAM_FLAG_ARTILLERY (1 << 1)
#define JAAM_FLAG_URBAN_FIGHTS (1 << 2)
#define JAAM_FLAG_CHEMICAL (1 << 3)
#define JAAM_FLAG_NUCLEAR (1 << 4)
#define JAAM_FLAG_DRONE (1 << 5)
#define JAAM_FLAG_MISSILE (1 << 6)
#define JAAM_FLAG_KAB (1 << 7)
#define JAAM_FLAG_BALLISTIC (1 << 8)
#define JAAM_FLAG_EXPLOSION (1 << 9)
#define JAAM_FLAG_RECON_DRONE (1 << 10)
#define JAAM_FLAG_YELLOW_LEVEL (1 << 11)
#define JAAM_FLAG_RED_LEVEL (1 << 12)
```

## Відладка

```cpp
void debug_jaam_state() {
    Serial.println("=== JAAM регіональна система тривог ===");
    
    if (!airAlertWebsocketConnected()) {
        Serial.println("WebSocket: НЕ ПІДКЛЮЧЕНИЙ");
    } else {
        Serial.println("WebSocket: ПІДКЛЮЧЕНИЙ");
    }
    
    if (!airAlertWebsocketHasState()) {
        Serial.println("Стан: Очікуємо першого пакета від сервера");
    } else {
        Serial.println("Стан: Отримано");
    }
    
    Serial.print("Активних регіонів: ");
    Serial.println(airAlertRegionStateGetCount());
    
    Serial.print("м. Київ прапорці: ");
    Serial.println(airAlertRegionStateGetFlags(31), BIN);
}
```

## Рекомендації

1. **Завжди розпочинайте з перевірки `airAlertWebsocketConnected()`** перед доступом до даних
2. **Використовуйте `airAlertRegionStateChanged()`** для розпізнавання нових тривог (10-секундне вікно)
3. **Не оновлюйте дисплей на кожну зміну** - використовуйте таймери для змінення оновлення
4. **Перевіримо `/airalert_now`** через REST для швидкої діагностики
5. **Експортуйте регіони через `/airalert_regions_list`** для веб-інтерфейсу
