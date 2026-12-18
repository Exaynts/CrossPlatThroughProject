# Changelog

## [v1.0] - 2026-12-18
### Added
- SQLite-бэкенд (DiaryDatabase) с миграцией из JSON
- HTTP-загрузка справочника блюд (NetworkManager)
- UDP-обнаружение устройств в LAN (NetworkDiscovery)
- Анимации UI (панель настроек, калорийность, fade-in, pulse)
- Юнит-тесты (6 классов, QTest)
- Кроссплатформенная сборка (Linux + Windows)
- Дистрибутивы dist/linux/ и dist/windows/
- Документация: README.md, user-guide.md, developer-guide.md

### Changed
- Переход с qmake на CMake
- Вынесение ядра в STATIC-библиотеку NutritionDiaryCore
- Пути к БД через QStandardPaths::AppDataLocation

### Fixed
- Most vexing parse в networkmanager.cpp
- Use-after-free в анимациях (DeleteWhenStopped)
- MOC redefinition в тестах
- NOT NULL constraint failed в SQLite
