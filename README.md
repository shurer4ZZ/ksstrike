# KCStrikes: направленные силовые атаки

SKSE-плагин для Skyrim 1.6.1170, вдохновлённый боевой системой Kingdom Come.

Когда захваченный в таргет враг заканчивает атаку, на нём появляются стрелки. Одна из пяти подсвечена: это направление, в котором открыт противник. Успейте ударить туда силовой атакой.

## Как играть

1. Захватите врага (True Directional Movement).
2. Дождитесь конца его атаки ближнего боя: появятся стрелки.
3. Выберите направление стиком или клавишами движения и проведите силовую атаку.

| Подсветка | Движение в момент начала замаха |
| --- | --- |
| Верх | вперёд |
| Низ | назад |
| Лево | влево |
| Право | вправо |
| Ромб в центре | стоять на месте |

| Результат | Урон |
| --- | --- |
| Верное направление | ×10 |
| Неверное направление | ×0,2 |
| Обычный удар или удар без стрелок | без изменений |

- На удар даётся 3 секунды, оставшееся время показывает полоска.
- Направление определяется в начале замаха. Если вы удерживаете атаку, отпустить кнопку нужно до конца этих 3 секунд.
- После окна (с ударом или без) у этого врага пауза 10 секунд.
- У каждого врага свой таймер, переключение цели его не останавливает.
- Луки, арбалеты, посохи, магия и удары щитом не учитываются.

## Требования

- Skyrim 1.6.1170
- SKSE64 2.2.6
- Address Library for SKSE Plugins (версия для 1.6.x)
- True Directional Movement и его зависимости
- Microsoft Visual C++ Redistributable x64

Необязательно: VanillaPlusControls (удержание силовой атаки), Thrust attacks (колющие удары).

## Установка

Установите архив через MO2 или Vortex и запускайте игру через SKSE. Файла `.esp` нет.

## Настройки

Файл `SKSE/Plugins/KCStrikes.ini`. Изменения применяются после перезапуска игры.

| Параметр | По умолчанию | Что делает |
| --- | --- | --- |
| `fWindowSeconds` | 3 | время на удар, секунды |
| `fCooldownSeconds` | 10 | пауза для врага, секунды |
| `fCorrectMult` | 10 | множитель урона за верное направление |
| `fWrongMult` | 0.2 | множитель урона за неверное |
| `fArrowSize` | 20 | размер стрелок (при высоте экрана 1080) |
| `bLog` | 1 | подробный лог, 0 отключает |

## Если что-то не работает

Лог: `Документы/My Games/Skyrim Special Edition/SKSE/KCStrikes.log`

- **Стрелки не появляются.** Проверьте, что враг в таргете и атаковал оружием ближнего боя или без оружия, а в логе есть строка `KCStrikes готов`.
- **Лога нет.** Игра запущена не через SKSE или плагин не установлен.
- **«True Directional Movement не найден».** Установите или включите этот мод.

## Удаление

Отключите мод в менеджере.

## Благодарности и лицензия

- Ersh: True Directional Movement и его API
- Авторы CommonLibSSE-NG (GPL-3.0)
- Команда SKSE
- Omar Cornut: Dear ImGui

Плагин использует CommonLibSSE-NG под GPL-3.0, поэтому при публикации приложите исходный код.

## Лицензия

KCStrikes, Copyright (C) 2026 shurer4ZZ

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

Полный текст лицензии находится в файле `LICENSE`. Сторонние компоненты сохраняют свои лицензии.
