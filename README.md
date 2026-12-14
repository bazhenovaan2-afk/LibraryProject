# Library — система учёта библиотеки

Консольное приложение на C++17 для учёта книг, читателей и выдач

## 0. Использование ИИ

ИИ (Qwen, ChatGPT) использовался как собеседник для обсуждения архитектуры классов и сверки с требованиями; частично использовался для генерации и отладки в сложных местах, также для нпаисания данного README

## 1. Как собрать и запустить 

### g++ (Linux / macOS / MinGW)

    g++ -std=c++17 -Wall -Wextra -g main.cpp BookItem.cpp -o library
    ./library

### MSVC (Windows)

    cl /std:c++17 /W4 /EHsc main.cpp BookItem.cpp /Fe library.exe
    library.exe

### Тестовый сценарий

    ./library << 'EOF'
    ... (см. раздел 11) ...
    EOF

На Windows: положить команды в demo.txt и запустить `library.exe < demo.txt`.

## 2. Предметная область и правила

- Книги: пять бумажных жанров (fiction, popular, science, children, textbook)
  и электронные (ebook).
- Бумажная книга выдаётся на 14 дней и только одному читателю
  одновременно.
- Электронная книга без срока и выдаётся многим читателям сразу.
- Читатель при регистрации получает билет C-<id> сроком на 365 дней;
  renew продлевает на 365 дней от max(текущий срок, сегодня).
- Истёкший билет → авто-бан (при tick или попытке take); бан блокирует take,
  но не put.
- Не более 3 бумажных книг на руках у одного читателя.
- Приём в фонд: подстрока damaged в названии (без учёта регистра) → отказ
  с исключением (Acceptor, аналог техосмотра).
- Время — внутренний счётчик дней; tick [n] продвигает его на n дней.

## 3. Схема наследования

    BookItem (абстрактный базис)             TimeLimited (абстрактный базис)
    ├── Book (абстрактный: общие поля бумажных книг)
    │   ├── FictionBook  : Book, TimeLimited   ← множественное наследование
    │   ├── PopularBook  : Book, TimeLimited   ← множественное наследование
    │   ├── ScienceBook  : Book, TimeLimited   ← множественное наследование
    │   ├── ChildrenBook : Book, TimeLimited   ← множественное наследование
    │   └── TextbookBook : Book, TimeLimited   ← множественное наследование
    └── EBook (напрямую от BookItem: без срока, много читателей)

    LibraryCard и Reader — вне иерархии книг

Ромба нет: TimeLimited не родственен BookItem, virtual-наследование не нужно.
Динамическое связывание: печать через виртуальные print/describe по ссылке на
BookItem (list, check), выдача/возврат через виртуальные take/put, проверка выдачи через isOnLoan, срок через
TimeLimited::loanDays — обходы без dynamic_cast ради печати.

## 4. Архитектура: домен / бизнес-логика / UI

| Файл | Содержимое |
|---|---|
| Errors.hpp | иерархия исключений LibraryError → InspectionError, ArgumentError |
| BookItem.hpp/.cpp | абстрактные базисы BookItem и TimeLimited; operator<< в .cpp |
| Books.hpp | BookSpec, Book, пять жанровых классов, EBook |
| Readers.hpp | LibraryCard (weak_ptr на читателя), Reader |
| Service.hpp | Acceptor — приём книги в фонд |
| Registry.hpp | шаблонный класс Registry<T, Cap, Ptr> + явная специализация |
| Algorithms.hpp | шаблонные функции findById, filter |
| Library.hpp | Library — вся бизнес-логика |
| main.cpp | консольный UI: разбор команд, печать, catch |

Биизнес-логика возвращает данные (vector<string>, vector<const BookItem*>,
int); печатает только main. Доменные классы не связаны с консолью.

## 5. Smart-указатели

- unique_ptr — Registry<BookItem, 1000> единолично владеет книгами;
  Reader владеет своим билетом. Сырого delete нет.
- shared_ptr — Registry<Reader, 500, std::shared_ptr<Reader>> владеет
  читателями; BookSpec (автор, название) разделяется между экземплярами
  с одинаковыми названием и автором. Кэш Library::specs_ использует пару
  (название, автор) как ключ.
- weak_ptr — LibraryCard хранит невладеющую ссылку на своего читателя
  (owner_); она создаётся из настоящего владеющего shared_ptr, а lock()
  используется в ownerName(). Цикла владения нет.
- Reader::create создаёт читателя под управлением shared_ptr, затем создаёт
  его билет и возвращает готового читателя. Конструктор Reader приватный,
  копирование и перемещение самого Reader запрещены.

## 6. Исключения

| Класс | Когда бросается |
|---|---|
| InspectionError | подстрока damaged в названии при add |
| ArgumentError | разбор команд в main (invalid arguments…, unknown command…) и все доменные отказы: empty id, duplicate id, unknown add type / book / user, user is banned, card expired, limit exceeded, book is already taken / book is not taken / wrong holder, already has access / no access, book is on loan / book has readers, tick must be >= 1, library is full, unsupported book type |

throw — внутри доменных операций; печать error: … — только в catch в main.
Registry::add бросает ArgumentError при переполнении; предварительные проверки
вместимости в Library сохранены, чтобы не создавать объекты и описания зря.
Исключение передаётся в существующий catch в main.

## 7. Шаблоны

- Registry<T, Cap, Ptr = std::unique_ptr<T>> — журнал до Cap объектов;
  тип умного указателя Ptr задаётся третьим параметром. Реально используется
  дважды: Registry<BookItem, 1000> и Registry<Reader, 500, std::shared_ptr<Reader>>.
  Явная специализация Registry<std::string, 0> — заглушка, демонстрация специализации.
- findById<T, Cap, Ptr> (две перегрузки: T* и const T*) — поиск по id в любом
  основном Registry; обёртки Library::findBook / findReader.
- filter<T, Cap, Ptr, Pred> — выборка по предикату; используется в list, search,
  overdue, report и чистке specs_.

## 8. Move-семантика и лямбды

- std::move: unique_ptr и shared_ptr в Registry::add, shared_ptr по значению
  + move в конструкторах книг, weak_ptr в конструкторе LibraryCard.
- Лямбды со стандартными алгоритмами: компараторы std::sort (list, search,
  overdue), std::count_if (подсчёт бумажных для лимита), предикаты в filter.

## 9. Команды

| Команда | Смысл |
|---|---|
| add fiction\|popular\|science\|children\|textbook id title author | бумажная книга (14 дней) |
| add ebook id title author | электронная книга |
| add user id name | читатель + билет |
| take bookId userId | выдача |
| put bookId userId | возврат / снятие э-доступа |
| check userId | статус + билет + книги на руках |
| ban userId / unban userId | бан / снятие бана |
| renew userId | продление билета |
| list | все книги, сортировка по id |
| find substr | поиск подстроки в названии или авторе |
| overdue | просроченные выдачи (или no overdue books) |
| report | сводка: книги / на руках / просрочки, читатели / баны |
| tick [n] | продвинуть время на n дней (по умолчанию 1) |
| remove id | убрать книгу (если не выдана) |
| quit | выход |

## 10. Демо-сценарий

Ввод:

    add user U1 Anna
    add user U2 Boris
    add fiction B-1 Kolobok Fox
    add science B-2 Quantum Bird
    add children B-3 ABC Pushkin
    add ebook E-1 Dune Herbert
    add fiction B-4 damagedWar Tolstoy
    list
    take B-1 U1
    take E-1 U1
    take E-1 U2
    take B-1 U2
    find quan
    tick 15
    check U1
    overdue
    put B-1 U1
    ban U2
    take B-2 U2
    unban U2
    take B-2 U2
    tick 351
    check U2
    renew U2
    unban U2
    report
    remove B-3
    quit

Вывод:

    error: inspection rejected
    B-1 Kolobok
    B-2 Quantum
    B-3 ABC
    E-1 Dune
    error: book is already taken
    B-2 Quantum
    day 15
    U1 Anna: active
    card C-U1: valid until day 365
    B-1 Kolobok: taken day 0, due day 14, OVERDUE
    E-1 Dune: ebook, since day 0
    B-1 Kolobok: user U1, overdue by 1 days
    error: user is banned
    day 366
    U2 Boris: banned
    card C-U2: expired (day 365)
    E-1 Dune: ebook, since day 0
    B-2 Quantum: taken day 15, due day 29, OVERDUE
    books: 4 (on loan: 2, overdue: 1)
    readers: 2 (banned: 1)

Сценарий покрывает: приём в фонд и отказ техосмотра, выдачу/возврат,
электронную книгу с двумя читателями, поиск, просрочку (tick 15 > дедлайн 14),
бан/разбан, истечение билета (tick 351 → день 366 > 365) с авто-баном,
продление билета, отчёты и удаление.
