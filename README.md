# cpu2led

Мигает светодиодом клавиатуры (по умолчанию — Num Lock) с частотой, зависящей от загрузки CPU. Простой демон под Linux, без внешних зависимостей, только `/proc/stat` и `/sys/class/leds/`.

Чем выше загрузка CPU — тем чаще мигает LED. Ниже порога загрузки LED просто не мигает (выключен).

## Как это работает

- Загрузка CPU считывается из `/proc/stat` каждые `CHECK_INTERVAL` секунд.
- Загрузка линейно отображается в частоту мигания: от `MIN_FREQ` Гц при `MIN_LOAD`% до `MAX_FREQ` Гц при `MAX_LOAD`%.
- При загрузке ≤ `MIN_LOAD`% светодиод гаснет.
- Мигание и измерение загрузки работают в отдельных потоках.

Все константы задаются в начале [main.cpp](main.cpp).

## Выбор LED

По умолчанию используется Num Lock. Какой именно LED мигает — задаётся константой `LED_NAME` в [main.cpp](main.cpp):

```cpp
constexpr std::string_view LED_NAME = "numlock";
```

Программа ищет в `/sys/class/leds/` первую директорию, имя которой содержит эту подстроку. Список доступных LED на своей машине можно посмотреть так:

```sh
ls /sys/class/leds/
```

Например:

```
input3::capslock
input3::numlock
input3::scrolllock
phy0-led
```

Чтобы мигать, скажем, Caps Lock вместо Num Lock, поменяйте константу:

```cpp
constexpr std::string_view LED_NAME = "capslock";
```

Можно указать и полное имя LED (например, `"input3::numlock"`), если нужен конкретный, а не первый подходящий. После изменения — пересоберите проект (см. ниже).

Если указанный LED не найден, программа при запуске выведет список всех доступных LED в системе, чтобы упростить подбор значения.

## Требования

- Linux (использует `/proc/stat` и `/sys/class/leds/`)
- Компилятор с поддержкой C++20 (GCC/Clang)
- CMake ≥ 3.20
- Права root для записи в `/sys/class/leds/*/brightness`

## Сборка

```sh
./build.sh
```

Соберёт проект в `build/` и скопирует готовый бинарник в `bin/cpu2led`.

## Установка

```sh
./install.sh
```

Установит бинарник в `/usr/local/bin/cpu2led` и выведет пример unit-файла systemd для запуска в фоне.

Ручной запуск (нужен root):

```sh
sudo ./bin/cpu2led
```

## Запуск как сервис (systemd)

`install.sh` печатает готовый шаблон. Кратко:

1. Создать `/etc/systemd/system/cpu2led.service` с содержимым, которое выводит `install.sh`.
2. Применить и запустить:

   ```sh
   sudo systemctl daemon-reload
   sudo systemctl enable --now cpu2led.service
   sudo systemctl status cpu2led.service
   ```

## Опции командной строки

```
Usage: cpu2led [OPTIONS]
Options:
  -h, --help     Show this help
  -v, --version  Show version
```

## Лицензия

Не указана.
