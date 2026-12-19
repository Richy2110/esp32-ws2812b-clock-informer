# JAAM API Testing Script for Windows PowerShell
# Скрипт для тестирования интеграции с JAAM API

Write-Host "╔════════════════════════════════════════════════════╗" -ForegroundColor Cyan
Write-Host "║   ТЕСТИРОВАНИЕ JAAM API ДЛЯ ВОЗДУШНИХ ТРИВОГ      ║" -ForegroundColor Cyan
Write-Host "╚════════════════════════════════════════════════════╝" -ForegroundColor Cyan
Write-Host ""

# Test 1: Получить текущий статус тревог (компактный формат v3)
Write-Host "📡 Получение статуса тревог v3 (компактный формат)..." -ForegroundColor Yellow
Write-Host ""

try {
    $headers = @{
        "Accept" = "application/json"
        "User-Agent" = "ClockWS2812B/1.0"
    }
    
    $response = Invoke-WebRequest -Uri "https://jaam.net.ua/alerts_statuses_v3.json" `
                                 -Headers $headers `
                                 -UseBasicParsing
    
    $jsonContent = $response.Content | ConvertFrom-Json
    $jsonContent | ConvertTo-Json | Write-Host
    
    Write-Host ""
    Write-Host "✅ УСПЕШНО: Получены данные о тревогах" -ForegroundColor Green
    Write-Host ""
    
    # Show sample regions
    Write-Host "📊 Примеры регионов:" -ForegroundColor Cyan
    $jsonContent.states | GetEnumerator | Select-Object -First 5 | ForEach-Object {
        $status = if ($_.Value) { "🔴 ТРЕВОГА" } else { "🟢 СПОКОЙНО" }
        Write-Host "  $($_.Name): $status" -ForegroundColor $(if ($_.Value) { "Red" } else { "Green" })
    }
} catch {
    Write-Host "❌ ОШИБКА: $_" -ForegroundColor Red
}

Write-Host ""
Write-Host "════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""

# Test 2: Получить информацию о статусе API
Write-Host "📡 Информация о последних обновлениях API..." -ForegroundColor Yellow
Write-Host ""

try {
    $headers = @{
        "Accept" = "application/json"
        "User-Agent" = "ClockWS2812B/1.0"
    }
    
    $response = Invoke-WebRequest -Uri "https://jaam.net.ua/api_status.json" `
                                 -Headers $headers `
                                 -UseBasicParsing
    
    $jsonContent = $response.Content | ConvertFrom-Json
    $jsonContent | ConvertTo-Json | Write-Host
    
    Write-Host ""
    Write-Host "✅ УСПЕШНО: Получена информация о статусе API" -ForegroundColor Green
} catch {
    Write-Host "❌ ОШИБКА: $_" -ForegroundColor Red
}

Write-Host ""
Write-Host "════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""
Write-Host "РЕКОМЕНДАЦИИ:" -ForegroundColor Yellow
Write-Host "  • Используйте /alerts_statuses_v3.json (компактный)" -ForegroundColor Cyan
Write-Host "  • Опрашивайте не чаще чем раз в 30 секунд" -ForegroundColor Cyan
Write-Host "  • Текущий интервал в коде: 10 секунд (можно оптимизировать)" -ForegroundColor Cyan
Write-Host ""
Write-Host "API Документация:" -ForegroundColor Green
Write-Host "  • https://jaam.net.ua/api" -ForegroundColor Cyan
Write-Host "  • https://info.jaam.net.ua/api/rest/" -ForegroundColor Cyan
