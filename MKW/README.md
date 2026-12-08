# Модульна контрольна робота з ООП (Варіант 15)

**Дисципліна:** Об'єктно-орієнтоване програмування  
**Виконав:** Матвіїв Ростислав Степанович, група ІМ-55 (КПІ ім. Ігоря Сікорського, ФІОТ)

## Структура

- `q1.cpp` — **Поліморфізм при множинному успадкуванні** (віртуальне успадкування `SceneObject`, інтерфейси `IDrawable` та `IMovable`, `CubeObject`, перехресний `dynamic_cast` і зсув вказівників).
- `q2.cpp` — **Контейнер `std::map`** (шкала ключових кадрів анімації `KeyFrame`, автосортування за часом, `find()`, `lower_bound()`, `erase()`).
- `q3.cpp` — **Патерн Adapter** (адаптер об'єктів `ScreenAdapter` між `ICanvas` у нормалізованих координатах та `OldPixelScreen` у пікселях).
- `Makefile` — збірка, запуск та очищення проєкту.

## Збірка та запуск

### Через Makefile (Windows / MSYS2 UCRT64)

Збірка всіх програм:
```bash
mingw32-make
```

Запуск усіх трьох прикладів по черзі (з коректним відображенням кирилиці в `q2`):
```bash
mingw32-make run1 && chcp.com 65001 && mingw32-make run2 && mingw32-make run3
```

Запуск окремо:
```bash
mingw32-make run1
chcp.com 65001 && mingw32-make run2
mingw32-make run3
```

Очищення скомпільованих `.exe` файлів:
```bash
mingw32-make clean
```

*(У Linux / macOS або якщо встановлено GNU Make, використовуй `make` замість `mingw32-make`.)*

### Вручну через `g++`

```bash
g++ -std=c++17 -Wall -Wextra q1.cpp -o q1.exe && ./q1.exe
g++ -std=c++17 -Wall -Wextra q2.cpp -o q2.exe && ./q2.exe
g++ -std=c++17 -Wall -Wextra q3.cpp -o q3.exe && ./q3.exe
```