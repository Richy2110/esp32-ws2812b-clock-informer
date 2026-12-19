#ifndef jaam_regions_h
#define jaam_regions_h

#include <Arduino.h>

// JAAM регіони України з ID 
struct JaamRegion {
	const char* ua_name;      // Українська назва
	const char* ru_name;      // Російська назва
	const char* en_name;      // Англійська назва
	uint16_t id;              // ID регіону у JAAM
	uint16_t parent_id;       // ID батьківської області (0 якщо це область)
};

// Список всіх регіонів JAAM (Області та міста)
// ID регіонів за офіційною документацією JAAM та таблицею з web.cpp
static const JaamRegion JAAM_REGIONS[] PROGMEM = {
	// Області (Oblasts) та міста
	{"Хмельницька", "Хмельницкая", "Khmelnytsky", 3, 0},
	{"Вінницька", "Винницкая", "Vinnytsia", 4, 0},
	{"Рівненська", "Ровенская", "Rivne", 5, 0},
	{"м. Харків", "г. Харьков", "Kharkiv city", 6, 22},
	{"м. Запоріжжя", "г. Запорожье", "Zaporizhzhia city", 7, 12},
	{"Волинська", "Волынская", "Volyn", 8, 0},
	{"Дніпропетровська", "Днепропетровская", "Dnipropetrovsk", 9, 0},
	{"Житомирська", "Житомирская", "Zhytomyr", 10, 0},
	{"Закарпатська", "Закарпатская", "Zakarpattia", 11, 0},
	{"Запорізька", "Запорожская", "Zaporizhzhia", 12, 0},
	{"Іванофранківська", "Ивано-Франковская", "Ivano-Frankivsk", 13, 0},
	{"Київська", "Киевская", "Kyiv", 14, 0},
	{"Кіровоградська", "Кировоградская", "Kirovohrad", 15, 0},
	{"Луганська", "Луганская", "Luhansk", 16, 0},
	{"Миколаївська", "Николаевская", "Mykolaiv", 17, 0},
	{"Одеська", "Одесская", "Odesa", 18, 0},
	{"Полтавська", "Полтавская", "Poltava", 19, 0},
	{"Сумська", "Сумская", "Sumy", 20, 0},
	{"Тернопільська", "Тернопольская", "Ternopil", 21, 0},
	{"Харківська", "Харьковская", "Kharkiv", 22, 0},
	{"Херсонська", "Херсонская", "Kherson", 23, 0},
	{"Черкаська", "Черкасская", "Cherkasy", 24, 0},
	{"Чернігівська", "Черниговская", "Chernihiv", 25, 0},
	{"Чернівецька", "Черновицкая", "Chernivtsi", 26, 0},
	{"Львівська", "Львовская", "Lviv", 27, 0},
	{"Донецька", "Донецкая", "Donetsk", 28, 0},
	{"м. Донецьк", "г. Донецк", "Donetsk city", 29, 28},
	{"м. Луганськ", "г. Луганск", "Luhansk city", 30, 16},
	{"м. Київ", "г. Киев", "Kyiv city", 31, 14},
	{"Автономна Республіка Крим", "Автономная Республика Крым", "Autonomous Republic of Crimea", 9999, 0},
};

#define JAAM_REGIONS_COUNT (sizeof(JAAM_REGIONS) / sizeof(JAAM_REGIONS[0]))

// Структура для зберігання стану тривог по регіонам
struct JaamRegionAlert {
	uint16_t region_id;
	uint16_t flags;
	uint32_t last_update;
};

// Максимальна кількість регіонів для відстеження
#define MAX_TRACKED_REGIONS 5

// Структура для відстеження змін в регіонах
struct JaamRegionState {
	JaamRegionAlert regions[MAX_TRACKED_REGIONS];
	uint8_t count;
	uint32_t last_state_change;
};

// Функція для пошуку регіону за ID
inline const JaamRegion* jaam_find_region_by_id(uint16_t id) {
	for (uint16_t i = 0; i < JAAM_REGIONS_COUNT; i++) {
		if (pgm_read_word(&JAAM_REGIONS[i].id) == id) {
			return &JAAM_REGIONS[i];
		}
	}
	return nullptr;
}

// Функція для пошуку регіону за назвою (Українська)
inline const JaamRegion* jaam_find_region_by_name(const char* name) {
	for (uint16_t i = 0; i < JAAM_REGIONS_COUNT; i++) {
		if (strcasecmp_P(name, JAAM_REGIONS[i].ua_name) == 0 ||
		    strcasecmp_P(name, JAAM_REGIONS[i].ru_name) == 0 ||
		    strcasecmp_P(name, JAAM_REGIONS[i].en_name) == 0) {
			return &JAAM_REGIONS[i];
		}
	}
	return nullptr;
}

// Отримати назву регіону відповідною мовою
inline const char* jaam_get_region_name(uint16_t id, uint8_t lang) {
	const JaamRegion* region = jaam_find_region_by_id(id);
	if (!region) return "Unknown";
	
	switch (lang) {
		case 0: return region->en_name;  // English
		case 1: return region->ru_name;  // Russian
		case 2: return region->ua_name;  // Ukrainian
		default: return region->ua_name;
	}
}

#endif
