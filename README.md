# Каталогизатор личной коллекции виниловых пластинок

Клиент-серверное приложение на C++17 / Qt 6 / CMake.

```
GUI-клиент (Qt Widgets)  <--TCP, JSON-->  Сервер (QTcpServer)  <--HTTPS, JSON-->  MusicBrainz API
```

* **Клиент** показывает таблицу пластинок, ищет, добавляет, изменяет, удаляет.
* **Сервер** хранит каталог (файл `catalog.json`) и по запросу клиента ищет данные об альбоме в MusicBrainz.
* **Внешний API** - [MusicBrainz](https://musicbrainz.org/doc/MusicBrainz_API), ключ не нужен.
  Ограничение сервиса - примерно один запрос в секунду.

## Структура

| Каталог | Что внутри |
|---|---|
| `src/core` | логика без сети и GUI: `Record`, `Catalog`, `Storage`, `Protocol`, `CommandHandler`, `RecordTableModel` |
| `src/net` | `Server`, `ClientConnection`, `IMetadataProvider`, `MusicBrainzProvider` |
| `server/` | исполняемый файл сервера |
| `client/` | GUI-клиент: `MainWindow`, `RecordDialog` |
| `tests/` | Qt Test, по одному набору на класс |

## Сборка

Нужны CMake >= 3.16, компилятор C++17 и Qt 6 (модули Core, Network, Widgets, Test).

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/путь/к/Qt/6.x/gcc_64
cmake --build build -j
```

## Запуск

```bash
./build/server/vinyl_server [порт=9999] [файл=catalog.json]
./build/client/vinyl_client [хост=localhost] [порт=9999]
```

Сначала запускается сервер, затем один или несколько клиентов.

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

Покрытие (нужен `lcov`, GCC или Clang):

```bash
./coverage.sh        # отчёт: build-cov/coverage/index.html
```

## Протокол

Одно JSON-сообщение на строку (`\n` в конце).

| Команда | Запрос | Успешный ответ |
|---|---|---|
| `list` | `{"cmd":"list"}` | `{"cmd":"list","ok":true,"records":[...]}` |
| `search` | `{"cmd":"search","query":"floyd"}` | как `list` |
| `add` | `{"cmd":"add","record":{...}}` | `{"cmd":"add","ok":true,"id":5}` |
| `update` | `{"cmd":"update","id":5,"record":{...}}` | `{"cmd":"update","ok":true,"id":5}` |
| `remove` | `{"cmd":"remove","id":5}` | `{"cmd":"remove","ok":true,"id":5}` |
| `lookup` | `{"cmd":"lookup","artist":"..","title":".."}` | `{"cmd":"lookup","ok":true,"results":[{artist,title,year,mbid}]}` |

Ошибка: `{"cmd":"...","ok":false,"error":"текст"}`.

Правила каталога: обязательны исполнитель и название; год - 0 (не указан) или 1900-2100;
запись с тем же исполнителем, названием и годом (без учёта регистра) повторно не добавляется.
