# Как работает исправление Alert Types

## Сценарий 1: Первая активация тревоги с типом "Артиллерия"

### Пакет 0xA1 (состояние)
1. Приходит пакет 0xA1 с флагом артиллерии (бит 1)
2. `jaamRegionFlags` устанавливаются на новое значение
3. `jaamNeedsStateApply = true`

### Вызов `airAlertWebsocketLoop()`
1. Флаги комбинируются: `flags = jaamRegionFlags | jaamParentFlags | jaamEventFlags`
2. Вызывается `aa_apply_flags(flags, false, false)` (forceTelegram=false)
3. В `aa_apply_flags()`:
   - `newFlags = flags & ~oldFlags` (будут только новые флаги, т.к. oldFlags=0)
   - На экран выводятся ВСЕ типы угроз через `airAlertThreatsText(flags)`
   - В Telegram отправляются только новые типы: `airAlertThreatsText(newFlags)`

### Результат на экране
```
🚨 Артилерійська небезпека
```

### Результат в Telegram
```
🚨 Повітряна тривога!
Артилерійська небезпека
```

---

## Сценарий 2: Добавление второго типа через пакет 0xA2 (событие)

### Пакет 0xA2 (событие)
1. Приходит пакет 0xA2 с флагами: артиллерия (1) + ракета (6)
2. `newEventFlags = 0x42` (биты 1 и 6)
3. `oldEventFlags = 0x02` (только артиллерия)
4. Так как `newEventFlags != jaamEventFlags`, устанавливается `jaamForceTelegram = true`
5. `jaamEventFlags = 0x42`
6. `jaamNeedsStateApply = true`

### Вызов `airAlertWebsocketLoop()`
1. Флаги: `flags = jaamRegionFlags(0) | jaamParentFlags(0) | jaamEventFlags(0x42) = 0x42`
2. Вызывается `aa_apply_flags(0x42, false, true)` (forceTelegram=true!)
3. В `aa_apply_flags()`:
   - `oldFlags = 0x02` (артиллерия)
   - `newFlags = flags = 0x42` (т.к. forceTelegram=true)
   - На экран выводятся ВСЕ типы: `airAlertThreatsText(0x42)`
   - **В Telegram отправляются ВСЕ типы**: `airAlertThreatsText(0x42)`
   - `jaamForceTelegram` обнуляется

### Результат на экране
```
🚨 Артилерійська небезпека
Ракетна загроза
```

### Результат в Telegram
```
🚨 Повітряна тривога!
Артилерійська небезпека
Ракетна загроза
```

---

## Сценарий 3: Запрос текущего статуса через команду

### Вызов `airAlertNotifyCurrent()`
1. Устанавливается `jaamForceTelegram = true`
2. Устанавливается `jaamNeedsStateApply = true`
3. Вызывается `airAlertWebsocketLoop()`
4. В `aa_apply_flags()` с `forceTelegram=true`:
   - **В Telegram отправляются ВСЕ текущие типы угроз**

### Результат в Telegram
Пользователь получит ВСЕ текущие типы угроз (даже если некоторые были добавлены давно)

---

## Ключевые отличия от старого кода

### Старый код
```cpp
// Показывал только главный тип на экране
msg.text = active && primary >= 0 ? aas.threat_text[primary] : aas.text_off;

// Отправлял только новые флаги в Telegram (flags & ~oldFlags)
String threats = airAlertThreatsText(newFlags);
```

### Новый код
```cpp
// Показывает ВСЕ типы на экране
String allThreats = airAlertThreatsText(flags);
msg.text = active && allThreats.length() > 0 ? allThreats : ...;

// Отправляет ВСЕ типы при forceTelegram, только новые иначе
String threats = forceTelegram
    ? airAlertThreatsText(flags)
    : airAlertThreatsText(newFlags);
```

---

## Случаи когда forceTelegram=true

1. **При изменении флагов события (0xA2 пакет)**
   - `newEventFlags != jaamEventFlags`

2. **При запросе текущего статуса**
   - Вызов `airAlertNotifyCurrent()`

---

## Преимущества

✅ **Полная информация**: Telegram теперь получает все активные типы угроз, а не только первый  
✅ **Визуальная информация**: На экране отображаются все типы на отдельных строках  
✅ **Своевременное обновление**: При новом пакете 0xA2 сразу отправляется полная информация  
✅ **Обратная совместимость**: Мелодии по-прежнему играют на основе главного типа  
✅ **Стандартная интеграция**: Используется существующая функция `airAlertThreatsText()`
