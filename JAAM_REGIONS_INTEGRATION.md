# JAAM Регіональна система тривог - Інтеграція

## Огляд

Система була розширена для забезпечення **повної підтримки регіональних тривог JAAM** з:

1. ✅ **WebSocket API** - постійне з'єднання для миттєвих оновлень
2. ✅ **Таблиця регіонів JAAM** - всі області та великі міста України
3. ✅ **Відстеження змін** - система розпізнавання нових тривог
4. ✅ **REST API fallback** - для окремих запитів у разі розриву зв'язку
5. ✅ **Веб-інтерфейс** - експорт всіх доступних регіонів

## Новіі файли

### `include/jaam_regions.h`
Файл з повною таблицею регіонів JAAM України:

- **JaamRegion** - структура даних для регіону
  - `ua_name` - українська назва
  - `ru_name` - російська назва  
  - `en_name` - англійська назва
  - `id` -ID регіону у JAAM (від 1 до 31+)
  - `parent_id` - ID батьківської області (0 для областей)

- **JAAM_REGIONS[]** - масив всіх 26 регіонів
- **JAAM_REGIONS_COUNT** - кількість регіонів (26)

#### Регіони України за ID JAAM:
```
3   - Хмельницька
4   - Вінницька
5   - Рівненська
6   - м. Харків
7   - м. Запоріжжя
8   - Волинська
9   - Дніпропетровська
10  - Житомирська
11  - Закарпатська
12  - Запорізька
13  - Іванофранківська
14  - Київська
15  - Кіровоградська
16  - Луганська
17  - Миколаївська
18  - Одеська
19  - Полтавська
20  - Сумська
21  - Тернопільська
22  - Харківська
23  - Херсонська
24  - Черкаська
25  - Чернігівська
26  - Чернівецька
27  - Львівська
28  - Донецька
29  - м. Донецьк
30  - м. Луганськ
31  - м. Київ
9999 - Крим (анексована територія, невідомий регіон)
```

### Нові функції у `webClient.h`

```c
// Ініціалізація системи відстеження регіональних тривог
void airAlertRegionStateInit();

// Додавання або оновлення регіону до системи відстеження
void airAlertRegionStateAdd(uint16_t region_id, uint16_t flags);

// Очистка всіх даних про регіони
void airAlertRegionStateClear();

// Перевірка чи регіон щойно зміníш стан (останні 10 сек)
bool airAlertRegionStateChanged(uint16_t region_id);

// Отримання поточних прапорців тривог для регіону
uint16_t airAlertRegionStateGetFlags(uint16_t region_id);

// Отримання кількості активних регіонів зі змінами
uint8_t airAlertRegionStateGetCount();
```

### Змінене у `src/webClient.cpp`

1. **Включення нового файла**
   ```cpp
   #include "jaam_regions.h"
   ```

2. **Нові статичні змінні для управління станами регіонів**
   ```cpp
   static struct {
       uint16_t region_id;
       uint16_t flags;
       uint32_t last_update;
   } jaamRegionStates[MAX_TRACKED_REGIONS];
   static uint8_t jaamRegionStateCount = 0;
   static uint32_t jaamLastStateChange = 0;
   ```

3. **Ініціалізація при підключенні WebSocket**
   - Функція `airAlertWebsocketLoop()` тепер викликає `airAlertRegionStateInit()`
   - При переключенні з'єднання викликається `airAlertRegionStateClear()`

4. **Реалізація функцій управління станами регіонів**
   - `airAlertRegionStateInit()` - ініціалізація системи
   - `airAlertRegionStateAdd()` - додавання/оновлення регіону
   - `airAlertRegionStateClear()` - очистка
   - `airAlertRegionStateChanged()` - перевірка змін
   - `airAlertRegionStateGetFlags()` - отримання прапорців
   - `airAlertRegionStateGetCount()` - отримання кількості регіонів

### Змінене у `src/web.cpp`

1. **Включення нового файла**
   ```cpp
   #include "jaam_regions.h"
   ```

2. **Нова функція експорту регіонів**
   ```cpp
   void airalert_regions_list()
   ```
   - Роут: `/airalert_regions_list`
   - Формат: JSON з масивом всіх регіонів
   - Включає ID, назви (UA/RU/EN), батьківський регіон
   - Показує поточний стан тривог для кожного регіону

3. **Реєстрація роута**
   ```cpp
   HTTP.on(F("/airalert_regions_list"), airalert_regions_list);
   ```

## WebSocket протокол JAAM

### Коди тривог (flags)
```
Bit 0  - Повітряна тривога (air alert)
Bit 1  - Артилерійська небезпека (artillery)
Bit 2  - Вуличні бої (urban fights)
Bit 3  - Хімічна небезпека (chemical)
Bit 4  - Ядерна небезпека (nuclear)
Bit 5  - Дрон (UAV threat)
Bit 6  - Ракета (missile threat)
Bit 7  - КАБ (guided bomb)
Bit 8  - Балістична ракета (ballistic)
Bit 9  - Вибухи (explosions) - тільки 0xA2
Bit 10 - Розвідувальний дрон (recon drone)
Bit 11 - Жовтий рівень (yellow alert level)
Bit 12 - Червоний рівень (red alert level)
```

### Типи пакетів

**0xA1 - STATE (стан)**
- Перший пакет після підключення: повний стан всіх регіонів
- Наступні пакети: тільки змінені регіони
- Включає: `hash_actual`, `hash_previous` для перевірки цілісності

**0xA2 - NOTIFICATIONS (сповіщення)**
- Одноразові события (вибухи, ракети)
- БЕЗ попередньої стану, тільки нові события
- Немає хешів

## Розширення веб-інтерфейсу

### Новий JSON ендпоінт: `/airalert_regions_list`

Запит:
```
GET /airalert_regions_list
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

## Використання в коді

### Приклад 1: Перевірка чи регіон активний
```cpp
uint16_t flags = airAlertRegionStateGetFlags(31);  // м. Київ
if (flags & (1 << 0)) {
    // Повітряна тривога активна
}
if (flags & (1 << 12)) {
    // Червоний рівень тривоги
}
```

### Приклад 2: Отримання всіх активних регіонів
```cpp
uint8_t count = airAlertRegionStateGetCount();
for (uint8_t i = 0; i < count; i++) {
    uint16_t region_id = jaamRegionStates[i].region_id;
    uint16_t flags = jaamRegionStates[i].flags;
    // Обробка регіону
}
```

### Приклад 3: Пошук назви регіону
```cpp
const JaamRegion* region = jaam_find_region_by_id(31);
if (region) {
    Serial.println(region->ua_name);  // "м. Київ"
}
```

## Збереженого попередніх станів

Система автоматично розпізнає нові тривоги:
- Коли приходить пакет з новими прапорцями для регіону
- Система зберігає час змін (`last_update`)
- Функція `airAlertRegionStateChanged()` повертає `true` для регіонів, змінених останні 10 секунд

## Коди відповіді

Функція `airAlertUpdate()` повертає:
- `1` - успішно (нема змін або локація не установлена)
- `2` - помилка HTTP запиту
- `3` - помилка підключення
- `4` - перевищен лімит запитів (HTTP 429)

## Технічні параметри

### Лімити Запитів
- **WebSocket**: постійна в'язь, немає лімітів (на відповідь від JAAM)
- **REST API**: не частіше ніж 1 раз на 30 секунд для одного ендпоінту

### Таймаути
- **WebSocket reconnect**: 30 сек після розриву (базовий + jitter)
- **WebSocket ping/pong**: 20 сек
- **Event timeout**: 5 хвилин (сповіщення видаляються)
- **Region state timeout**: 10 сек (розпізнавання активних змін)

### Версія клієнта
- **Service ID**: `clock-ws2812b-alarm` (однакова для всіх інстанцій)
- **Version**: `2.6.1-jaam2`
- **User-Agent**: `ClockWS2812B/2.6.1-jaam2`

## Терміни використання

За правилами JAAM API (CC BY-NC 4.0):
- ✅ Особисті проекти
- ✅ Волонтерські проекти
- ✅ Освітні проекти
- ❌ Комерційне використання потребує дозволу

Контакт JAAM: [@jaam_support_bot](https://t.me/jaam_support_bot)

## Атрибуція

Дані поступають від **JAAM** (https://jaam.net.ua)
