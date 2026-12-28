# JAAM Regional Alerts - Usage Examples

## Overview
The new `/airalert_regions` endpoint provides real-time status of air alerts across all Ukrainian regions tracked by JAAM WebSocket.

## API Endpoint: GET /airalert_regions

### Response Format
```json
{
  "ok": 1,
  "count": 3,
  "regions": [
    {
      "id": 14,
      "flags": 2048,
      "level": 1
    },
    {
      "id": 31,
      "flags": 4096,
      "level": 2
    },
    {
      "id": 25,
      "flags": 0,
      "level": 0
    }
  ]
}
```

### Response Fields
- **ok**: 1 if WebSocket has received at least one state packet, 0 otherwise
- **count**: Number of regions currently being tracked (0-5, limited by MAX_TRACKED_REGIONS)
- **regions**: Array of region alert statuses
  - **id**: JAAM region ID (3-31 for Ukrainian regions)
  - **flags**: Raw 16-bit flag value from JAAM protocol
  - **level**: Alert level (0=no alert, 1=yellow, 2=red)

## Code Examples

### Python
```python
import requests
import json

device_ip = "192.168.1.100"  # Your device IP
url = f"http://{device_ip}/airalert_regions"

response = requests.get(url)
data = response.json()

print(f"WebSocket connected: {data['ok']}")
print(f"Regions tracked: {data['count']}")

for region in data['regions']:
    level_name = ["No alert", "Yellow", "Red"][region['level']]
    print(f"Region {region['id']}: {level_name} (flags: {region['flags']})")
```

### JavaScript
```javascript
async function checkRegionalAlerts() {
    const response = await fetch('/airalert_regions');
    const data = await response.json();
    
    if (!data.ok) {
        console.log("WebSocket not ready yet");
        return;
    }
    
    console.log(`Tracking ${data.count} regions:`);
    data.regions.forEach(region => {
        const levels = ["No alert", "Yellow", "Red"];
        console.log(`Region ${region.id}: ${levels[region.level]}`);
    });
}

// Check every 5 seconds
setInterval(checkRegionalAlerts, 5000);
```

### bash/curl
```bash
#!/bin/bash

# Get all regions status
curl -s http://192.168.1.100/airalert_regions | jq .

# Extract only region IDs with red alerts
curl -s http://192.168.1.100/airalert_regions | jq '.regions[] | select(.level == 2) | .id'

# Count regions with any alert
curl -s http://192.168.1.100/airalert_regions | jq '.regions | length'
```

### C++ (Arduino)
```cpp
#include <ArduinoJson.h>
#include <HTTPClient.h>

void checkRegionalAlerts() {
    HTTPClient http;
    if (!http.begin("http://192.168.1.100/airalert_regions")) {
        Serial.println("Failed to begin HTTP");
        return;
    }
    
    int httpCode = http.GET();
    if (httpCode != 200) {
        Serial.printf("HTTP Error: %d\n", httpCode);
        return;
    }
    
    JsonDocument doc;
    deserializeJson(doc, http.getStream());
    
    if (!doc["ok"]) {
        Serial.println("WebSocket not ready");
        return;
    }
    
    Serial.printf("Regions: %d\n", doc["count"].as<int>());
    
    for (JsonObject region : doc["regions"].as<JsonArray>()) {
        uint16_t id = region["id"];
        uint8_t level = region["level"];
        uint16_t flags = region["flags"];
        
        const char* levelName[] = {"No alert", "Yellow", "Red"};
        Serial.printf("Region %d: %s (flags: 0x%04X)\n", 
                      id, levelName[level], flags);
    }
    
    http.end();
}
```

## Understanding Alert Levels

Alert level is computed from region flags:
- **Level 0**: No alert (flags = 0 or no threat bits set)
- **Level 1**: Yellow alert (bit 11 set, indicating "Alert level: yellow")
- **Level 2**: Red alert (bit 12 set, indicating "Alert level: red")

## Understanding Flags

The 16-bit `flags` value contains multiple types of information:
```
Bits  0 - Air alert
Bits  1 - Artillery danger
Bits  2 - Street fights
Bits  3 - Chemical danger
Bits  4 - Nuclear danger
Bits  5 - Drone (UAV) threat
Bits  6 - Missile threat
Bits  7 - KAB (guided bomb) threat
Bits  8 - Ballistic threat
Bits  9 - Explosions
Bits 10 - Reconnaissance drone
Bit  11 - Alert level: YELLOW
Bit  12 - Alert level: RED
```

The alert level (bits 11-12) indicates the severity:
- Yellow: Threat detected but not critical
- Red: Critical threat, all clear shelters

## Regional Coverage

The device tracks up to 5 regions simultaneously (MAX_TRACKED_REGIONS=5). This is a hardware limit to conserve ESP32/ESP8266 memory.

Typically, the WebSocket sends the full state of all 31 Ukrainian regions, so the data is representative of the whole country.

## Update Frequency

Data updates when JAAM sends a new 0xA1 state packet from the WebSocket. This typically happens:
- Immediately after connecting (full state)
- When any region's alert status changes (delta updates)
- Based on JAAM's update frequency

No polling is needed - the WebSocket maintains a persistent connection.

## Integration Notes

1. **Initial State**: After device restart, the endpoint returns `"ok": 0` until the first WebSocket packet arrives (usually within 10-20 seconds)

2. **Regional Correlation**: To link region IDs to region names, refer to the JAAM_REGIONS table in `include/jaam_regions.h`:
   - Region 14 = Kyiv Oblast
   - Region 31 = Kyiv City
   - Region 25 = Lviv Oblast
   - etc.

3. **For Web Interface**: Create a visual map or list showing regional alert status by polling this endpoint every 5-10 seconds

4. **Error Handling**:
   - `"ok": 0` → WebSocket not initialized or no data received yet
   - `"count": 0` → No regions in state (unusual, but possible right after connecting)
   - Empty regions array → Valid state, all regions clear

## Status Display Example

```html
<div id="regional-alerts">
  <h2>Regional Alert Status</h2>
  <div id="status"></div>
</div>

<script>
async function updateRegionalStatus() {
    const response = await fetch('/airalert_regions');
    const data = await response.json();
    
    const status = document.getElementById('status');
    
    if (!data.ok) {
        status.innerHTML = '<p>Connecting to JAAM...</p>';
        return;
    }
    
    if (data.count === 0) {
        status.innerHTML = '<p>All regions: No alerts</p>';
        return;
    }
    
    let html = '<ul>';
    data.regions.forEach(region => {
        const levels = {0: 'green', 1: 'yellow', 2: 'red'};
        const color = levels[region.level];
        html += `<li style="color:${color}">
                   Region ${region.id}: 
                   ${['✓', '⚠️', '🚨'][region.level]}
                 </li>`;
    });
    html += '</ul>';
    status.innerHTML = html;
}

// Update every 5 seconds
setInterval(updateRegionalStatus, 5000);
updateRegionalStatus(); // Initial call
</script>
```

## Troubleshooting

### "count": 0 and regions is empty
- **Cause**: Device just restarted or WebSocket reconnected
- **Solution**: Wait 10-20 seconds for first JAAM packet

### "ok": 0
- **Cause**: WebSocket disabled in settings or not connected
- **Solution**: Enable air alerts in device web settings

### Region IDs are higher than 31
- **Cause**: Not a valid Ukrainian region ID
- **Solution**: This shouldn't happen; check JAAM protocol documentation

### Data not updating
- **Cause**: WebSocket disconnected but device doesn't know yet
- **Solution**: Device will auto-reconnect within 30 seconds with exponential backoff

## Related Endpoints

- **GET /airalert_now** - Current device location alert status (unchanged)
- **GET /airalert_locations** - List of all JAAM regions with names
- **POST /save_airalert** - Configure JAAM settings for the device
