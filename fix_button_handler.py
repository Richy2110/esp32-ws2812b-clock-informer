#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Fix script for main.cpp button handler compilation error
Handles Cyrillic/Latin encoding issues and replaces problematic section
"""

import re

# Read the file with proper UTF-8 encoding
with open('src/main.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Define the corrected button handler section
new_handler = '''	// Button click handler
	if (!buttonHoldHandled && manualClickCount > 0 && lastClickTime > 0 && !currentButtonPressed) {
		if ((millis() - lastClickTime > 300)) {
			if (manualClickCount == 1) {
				if (wifiResetAwaitingConfirm) {
					wifiResetAwaitingConfirm = false;
					wifiResetRequestTime = 0;
				}
				if(aas.enable) {
					initRString(aas.state ? PSTR("Тревога") : PSTR("Нет тревоги"),
						aas.state
							? (aas.color_mode_on > 0 ? aas.color_mode_on : aas.color_on)
							: (aas.color_mode_off > 0 ? aas.color_mode_off : aas.color_off));
				} else {
					initRString(PSTR("Тревога отключена"), CRGB::White);
				}
				if(alarmStartTime) alarmsStop();
				fl_password_reset_req = false;
			}
			else if (manualClickCount == 2) {
				if (wifiResetAwaitingConfirm) {
					wifiResetAwaitingConfirm = false;
					wifiResetRequestTime = 0;
				}
				initRString("IP: "+wifi_currentIP());
				fl_password_reset_req = false;
			}
			else if (manualClickCount >= 3) {
				if (!wifiResetAwaitingConfirm) {
					wifiResetAwaitingConfirm = true;
					wifiResetRequestTime = millis();
					String msg = gs.language == 0 ? F("Confirm Reset") : gs.language == 1 ? F("Подтвердить") : F("Підтвердити");
					initRString(msg, CRGB::Yellow);
				} else {
					wifiResetAwaitingConfirm = false;
					wifiResetRequestTime = 0;
					if(!wifi_isPortal) wifi_startConfig(true);
					String msg = gs.language == 0 ? F("WiFi Reset") : gs.language == 1 ? F("Сброс WiFи") : F("Скидання WiFі");
					initRString(msg, CRGB::OrangeRed);
					fl_password_reset_req = false;
					manualClickCount = 0;
					lastClickTime = 0;
				}
			}
			manualClickCount = 0;
			lastClickTime = 0;
		}
	}
	
	if (wifiResetAwaitingConfirm && (millis() - wifiResetRequestTime > 20000)) {
		wifiResetAwaitingConfirm = false;
		wifiResetRequestTime = 0;
		String msg = gs.language == 0 ? F("Cancelled") : gs.language == 1 ? F("Отменено") : F("Скасовано");
		initRString(msg, CRGB::Red);
	}'''

# Find and replace the problematic section
# Look for the start marker
pattern = r'(\s*// Обработка кликов.*?\n\s*if \(!buttonHoldHandled.*?)\n\s*// Таймаут отмены подтверждения'

# Use regex to find the section more flexibly
match = re.search(pattern, content, re.DOTALL | re.MULTILINE)

if match:
    # Replace with clean version
    content = content[:match.start(1)] + new_handler + '\n\t\n\t// Timeout for WiFi reset confirmation' + content[match.end():]
    
    # Write back with proper encoding
    with open('src/main.cpp', 'w', encoding='utf-8') as f:
        f.write(content)
    
    print("SUCCESS: Button handler fixed!")
    print("The file has been updated. You can now run: platformio run --environment esp32c3")
else:
    # If pattern doesn't match, try simpler approach
    lines = content.split('\n')
    start_idx = None
    end_idx = None
    
    # Find start of button handler section
    for i, line in enumerate(lines):
        if 'Обработка кликов' in line and 'if (!buttonHoldHandled' in lines[i+1]:
            start_idx = i
            break
    
    # Find end (the timeout check)
    if start_idx:
        for i in range(start_idx + 1, len(lines)):
            if 'Таймаут отмены' in lines[i]:
                end_idx = i - 2  # -2 for the blank line
                break
    
    if start_idx and end_idx:
        new_lines = lines[:start_idx] + new_handler.split('\n') + lines[end_idx+1:]
        with open('src/main.cpp', 'w', encoding='utf-8') as f:
            f.write('\n'.join(new_lines))
        print("SUCCESS: Button handler fixed using fallback method!")
    else:
        print("ERROR: Could not locate button handler section")
