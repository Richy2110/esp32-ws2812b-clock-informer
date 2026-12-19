#!/bin/bash
# JAAM API Testing Script
# Скрипт для тестирования интеграции с JAAM API

echo "╔════════════════════════════════════════════════════╗"
echo "║   ТЕСТИРОВАНИЕ JAAM API ДЛЯ ВОЗДУШНЫХ ТРЕВОГ      ║"
echo "╚════════════════════════════════════════════════════╝"
echo ""

# Test 1: Получить текущий статус тревог
echo "📡 Получение статуса тревог v3 (компактный формат)..."
echo ""
curl -s -H "Accept: application/json" \
     -H "User-Agent: ClockWS2812B/1.0" \
     https://jaam.net.ua/alerts_statuses_v3.json | python3 -m json.tool

echo ""
echo "════════════════════════════════════════════════════"
echo ""

# Test 2: Получить статус с расширенной информацией (опционально)
echo "📡 Получение статуса тревог v2 (расширенный формат)..."
echo ""
curl -s -H "Accept: application/json" \
     -H "User-Agent: ClockWS2812B/1.0" \
     https://jaam.net.ua/alerts_statuses_v2.json | python3 -m json.tool | head -100

echo ""
echo "════════════════════════════════════════════════════"
echo ""

# Test 3: Информация о статусе API
echo "📡 Информация о последних обновлениях API..."
echo ""
curl -s -H "Accept: application/json" \
     -H "User-Agent: ClockWS2812B/1.0" \
     https://jaam.net.ua/api_status.json | python3 -m json.tool

echo ""
echo "════════════════════════════════════════════════════"
echo "✅ Тестирование завершено"
echo ""
echo "РЕКОМЕНДАЦИЯ:"
echo "• Используйте /alerts_statuses_v3.json (компактный)"
echo "• Опрашивайте не чаще чем раз в 30 секунд"
echo "• Текущий интервал в коде: 10 секунд (можно оптимизировать)"
