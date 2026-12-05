# Лекция 9.1. Функторы. Лямбда

1. [Вызываемый объект (Callable)](#callable)
1. [Функтор](#function_object)
   - [Функторы с состоянием](#function_object_with_fields)
   - [Компаратор](#comparator)
   - [Предикат](#predicate)
   - [Функторы в стандартной библиотеке STL](#stl_function_object)
1. [Лямбда-выражение](#lambda)
   - [Захват контекста](#lambda_capture)
   - [Висячие ссылки при захвате по ссылке](#lambda_capture_dangling_ref)
   - [Generic Lambdas (C++14)](#generic_lambda)


## Вызываемый объект (Callable) <a id="callable"></a>

В стандарте C++ часто используется понятие _callable_, относящееся ко всем
сущностям, к которым применима операция INVOKE (можно сказать вызова, но
это немного не точно):

- Указатели и ссылки на функцию
- Указатели на члены класса (поле и метод)
- Функторы
- Лямбды

Указатель на поле также является _callable_, но «вызов» для него — это 
**доступ к полю объекта**, а не исполнение функции.

## Функтор <a id="function_object"></a>

В C++ часто необходимо передать функцию в другую функцию (в алгоритм).
Можно передавать обычные сырые указатели на функции, но есть некоторые 
неудобства:

- не хранят состояние между вызовами
- плохо оптимизируются компилятором (вызов через указатель — это косвенный вызов, 
  его сложно заинлайнить)

Функтор (Function Object, функциональный объект) — это класс, у которого 
перегружен оператор вызова `operator()`. Благодаря этому, объект такого 
класса можно вызывать как функцию.

Оператор вызова является полноценным методом и может иметь произвольное число 
аргументов различных типов и произвольный тип возвращаемого значения.

Для создания функтора без состояния чаще используют структуры:

```c++
struct Printer {
    void operator()(const std::string& msg) const {
        std::cout << msg << std::endl;
    }
};

Printer p;
p("Hello");  // call
Printer{}("Hello"); // call
```

Оператор вызова `operator()` может быть шаблонным.

```c++
struct Sum {
    template<typename T>
    T operator()(const T& lhs, const T& rhs) const {
        return lhs + rhs;
    }
};
```

Только начиная с C++23 можно сделать оператор вызова `operator()` 
статическим `static`.

### Функторы с состоянием <a id="function_object_with_fields"></a>

Иногда может понадобиться хранить состояние между вызовами функции,
но `static` поля могут **НЕ** подходить, так как состояние может быть
не глобальным для всех вызовов, а может быть только для группы вызовов:

```c++
struct Shouter {
    int counter = 0;
    void operator()(const std::string& msg) {
        ++counter;
        std::cout << msg << " (called " << counter << " times)" << std::endl;
    }
};
```
- можно преобразовать в `class` и сделать поле приватным

### Компаратор <a id="comparator"></a>

Компаратор — это специальный вид функтора, который определяет правило 
сравнения двух объектов. Оператор возвращает `bool`, принимает объект 
по константной ссылке (для тяжёлых объектов), является `const` (так 
необходимо для работы с STL и константными объектами).

```c++
struct Greater {
    bool operator()(int a, int b) const {
        return a > b;
    }
};
std::sort(v.begin(), v.end(), Greater{});
```

Например, можно написать компаратор, который сравнивает строки без учёта
регистра:

```c++
struct LessCaseInsensitive {
    bool operator()(const std::string& lhs, const std::string& rhs) const {
        return std::lexicographical_compare(
            lhs.begin(), lhs.end(),
            rhs.begin(), rhs.end(),
            [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) <
                       std::tolower(static_cast<unsigned char>(b));
            });
    }
};
```
- в данном случае используется лямбда-выражение, но можно сравнить и в цикле
- приведение к нижнему регистру посимвольно корректно только для ASCII
- `std::tolower` принимает `int` и требует значение, представимое в
  `unsigned char`, либо `EOF`. Для `char` с отрицательным значением (а это 
  любой  байт кириллицы в UTF-8) будет **UB**, поэтому обязательно приведение
  `static_cast<unsigned char>`

Некоторые ассоциативные контейнеры принимают компаратор в качестве параметра 
шаблона:

```c++
std::set<std::string, LessCaseInsensitive> names;
names.insert("German"); // names = { "German" }
names.insert("geRMan"); // names = { "German" } i.e. "German" == "geRMan"
```

Компаратор может хранить, например, пороговое значение для сравнения:

```c++
struct ApproxEqual {
    double epsilon;
    bool operator()(double a, double b) const {
        return std::abs(a - b) < epsilon;
    }
};
// use
std::sort(v.begin(), v.end());
auto it = std::unique(v.begin(), v.end(), ApproxEqual{1e-6});
v.erase(it, v.end());
```
- `std::unique` **НЕ** удаляет элементы, а сдвигает уникальные в начало и
  возвращает итератор на новый логический конец, поэтому без `erase()` размер 
  вектора **НЕ** меняется
- **ВАЖНО** отметить, что такой компаратор, **НЕ** подходит для сортировки, 
  `std::set` и `std::map`, поскольку отсутствует транзитивность эквивалентности.
  Последние требуют строгое слабое упорядочение (strict weak ordering)

### Предикат <a id="predicate"></a>

Предикат — это функтор, используемый для проверки условий в алгоритмах, принимает
обычно аргумент, который необходимо проверить по условию, и возвращает `bool`.

```c++
struct IsEven {
    bool operator()(int x) const {
        return x % 2 == 0;
    }
};

std::vector<int> v = {1, 2, 3, 4};
auto it = std::find_if(v.begin(), v.end(), IsEven{}); // find value = 2
```

Алгоритмы стандартной библиотеки STL принимают функтор **по значению** и работают
со своей копией. Иногда это имеет значения, если внутри скрыта логика накапливания
состояния:

```c++
struct Counter {
    int calls = 0;
    bool operator()(int) { ++calls; return false; }
};

Counter pred;
std::count_if(v.begin(), v.end(), pred); // copy pred
std::cout << red.calls;   // 0
```

Если состояние необходимо разделять, функтор хранит указатель или при вызове
алгоритма используется `std::ref`:

```c++
Counter pred;
std::count_if(v.begin(), v.end(), std::ref(pred));
std::cout << c.calls;   // v.size()
```

**НО** конечно важно правильно использовать исходный алгоритм, чтобы
читающий код программист **НЕ** удивлялся написанной логики (принцип 
наименьшего удивления POLA/POLS).

Также, часто используется алгоритм `std::for_each`, который возвращает 
принимаемый функтор, что позволяет забрать накопленное состояние:

```c++
auto result = std::for_each(v.begin(), v.end(), Counter{});
std::cout << result.calls; // v.size()
```

### Функторы в стандартной библиотеке STL <a id="stl_function_object"></a>

Функторы расположены в заголовочном файле `<functional>`. Безусловно лучше
использовать стандартные функторы, если они есть. Функторы являются шаблонными
и будут работать с любым типом, у которого определена соответствующая операция.

Арифметические операции:

- `std::plus<>`
- `std::minus<>`
- `std::multiplies<>`
- `std::divides<>`
- `std::modulus<>`
- `std::negate<>`

Операции сравнения:

- `std::equal_to<>`
- `std::not_equal_to<>`
- `std::greater<>`
- `std::less<>`
- `std::greater_equal<>`
- `std::less_equal<>`

Логические операции:

- `std::logical_and<>`
- `std::logical_or<>`
- `std::logical_not<>`

Битовые операции:

- `std::bit_and<>`
- `std::bit_or<>`
- `std::bit_not<>`
- `std::bit_xor<>`

Важный момент, что начиная с C++14 в библиотеку добавили прозрачные (гетерогенные)
функторы, которые работают быстрее обычных. Прозрачные функторы используют perfect
forwarding.

Прозрачные функторы представляют собой специализацию шаблонного функтора для типа 
`void` с шаблонным оператором вызова и объявляет вложенный тип `is_transparent`.
Поэтому тип `T` лучше **НЕ** указывать при использовании стандартных функторов.

Особенности прозрачных функторов:

- аргументы **НЕ** приводятся к типу `T`, поэтому сравнение работает для
  разнотипных операндов (`std::less<>{}("abc", std::string("abc"))`)
- ассоциативные контейнеры получают гетерогенный поиск: `std::set<std::string,
  std::less<>>` находит элемент по `const char*` без создания временной строки

Устройство стандартного `std::less<>`:

```c++
template<typename T>
struct less {
    bool operator()(const T& a, const T& b) const {
        return a < b;
    }
};

template<>
struct less<void> {
    using is_transparent = void;
    template<typename T, typename U>
    auto operator()(T&& a, U&& b) const -> decltype(std::forward<T>(a) < std::forward<U>(b)) {
        return std::forward<T>(a) < std::forward<U>(b);
    }
};
```

В том же заголовочном файле присутствует прозрачная функция `std::invoke` (С++17), 
предназначенная для вызова _callable_ объекта с произвольным числом аргументов.
Функция `std::invoke` умеет работать также с указателями на члены, которые вызываются
не как функция:

```c++
struct Widget {
    int width = 3;
    int height = 4;
    void Draw() const {}
};

Widget w;
std::invoke(&Widget::width, w);    // field ptr + ptr
std::invoke(&Widget::height, &w);  // field ptr + object ptr
std::invoke(&Widget::Draw, w);     // method ptr
```

Класс `std::function` позволяет хранить вызываемый объект, стирая его тип (type
erasure): все лямбды, функторы и указатели на функции с совместимой сигнатурой
приводятся к одному типу `std::function<R(Args...)>`. Это главный способ передать
лямбду, не делая функцию шаблонной.

При хранении в `std::function` будет происходить косвенный вызов и также возможна
динамическая аллокация для лямбд с большим состоянием. Кроме того, `std::function`
требует, чтобы принимаемый объект был копируемым:

```c++
auto ptr = std::make_unique<Widget>();
auto w = [p = std::move(ptr)]() { p->draw(); }; // move-only lambda
std::function<void()> f = w; // compile error
```
- для таких лямбд используется `std::move_only_function` (C++23) или шаблонный
  параметр вместо `std::function`

## Лямбда-выражение <a id="lambda"></a>

Лямбда — это синтаксический сахар над анонимным функтором. Компилятор сам создает
класс с оператором вызова `operator()` и полями захвата.

Синтаксис: `[<capture>](<params>) <specifier> -> <return_type> { <body> }`

- `<capture>` - параметры захвата
- `<params>` - параметры оператора вызова
- `<specifier>` - по умолчанию оператор вызова `const`, поэтому его, как правило,
  не пишут, но если необходимо внутри тела менять поля, то следует указать
  `mutable`
- `-> <return_type>` - необязательная подсказка для вывода типа, будет выведена
  автоматически в зависимости от выражения `return` в теле
- `<body>` - тело лямбды

Тип лямбда-выражения - closure (кложура, замыкание). По сути это безымянный
уникальный класс, который имеет оператор вызова `operator()` и может иметь 
состояние. Следовательно, лямбда имеет уникальный тип, и нельзя переприсваивать
переменной разные лямбды.

Лямбда имеет свою область видимости, которая начинается сразу после `[]` и
заканчивается в конце тела `{}`.

Лямбда-выражение можно писать по месту, не создавая переменную

```c++
std::count_if(v.begin(), v.end(), IsEven{});
std::count_if(v.begin(), v.end(), [](int x) { return x % 2 == 0; });
```

Можно создать и сразу вызвать лямбду `([](){})();`

### Захват контекста <a id="lambda_capture"></a>

Захват контекста осуществляется в `[]`. Пустые скобки означают, что 
никакой контекст не захватывается.

Захват производится в момент создания лямбды, **НЕ** в момент вызова.

По значению можно захватить сразу все элементы `[=]`, но лучше всё же
прописать конкретные имена через запятую `[outer_var, some_var]`.

```c++
int threshold = 10;
auto is_greater = [threshold](int x) { return x > threshold; };
```

Если необходимо изменять захваченные по значению переменные, то 
необходимо добавить спецификатор `mutable` после `()`:

```c++
int c = 10, k = 11;
auto lambda_val = [c, k](int x) mutable { return c += k * x; };
```
- `mutable` снимает `const` только с `operator()`, но не с самих полей замыкания.
  
Если переменная объявлена `const`, её копия в замыкании тоже `const`, поэтому
присваивание остаётся ошибкой: 

```c++
const int c = 10, k = 11;
auto lambda_val = [c, k](int x) mutable { return c += k * x; };
// error: assignment of read-only variable 'c'
```

По ссылке захват переменных осуществляется с помощью амперсанда `&`.
Захватить все переменные по ссылке можно `[&]`:

```c++
int counter = 0;
auto lambda_ref = [&counter](int x) { counter += x; };
```

Захват всего контекста по значению и по ссылке:

```c++
auto lambda_aval = [=](int x) { return k * x + b; };
auto lambda_aref = [&](int x) { return c += k * x; };
```

Можно частично захватить аргументы по ссылке или по значению:

```c++
int c = 0, k = 1;
auto lambda_aval_cref = [=, &c](int x) { return c += k * x; };
auto lambda_aref_kval = [&, k](int x) { return c += k * x; };
```

Инициализирующий захват (C++14) или захват с переименованием:

```c++
auto pWidget = std::make_unique<Widget>();
auto foo = [w = std::move(pWidget)]() { w->draw(); };

int val = 18;
auto lambda_reval = [r = val](int x) { return r + x; };
auto lambda_reref = [&r = val](int x) { return r += x; };
```

Захват по константной ссылке:

```c++
const int c = 5;
auto l = [&c](int x) { c += x; return c; }; // error
auto lc = [&r = std::as_const(c)](int x) { r += x; return c; }; // error
```
- `std::as_const` находится в заголовочном файле `<utility>`

Захват внутри класса:

```c++
struct S {
    int x;
    void func() {
        [x]() mutable { x += 3; } (); // compile error, this was not captured
        [&x]() { x += 3; } (); // compile error, this was not captured
        [&this]() { x += 3; } (); // compiler error, cannot be captured by ref
        [=]() { x += 3; } (); // deprecated C++20
        [=, this] { x += 3;} (); // OK C++20
        
        [&ref = x]() { ref += 3; } (); // OK danger ref
        [x = x]() mutable { x += 3; } (); // OK field copy (C++14)
        [&]() { x += 3; } (); // OK implicit this, danger ptr copy
        [this]() { x += 3; } (); // OK danger ptr copy
        [*this]() mutable { x += 3; } (); // OK object copy (С++17)
    }
};
```
- `[x]`, `[&x]` - ошибка компиляции, поскольку `this` **НЕ** захватывается неявно,
  а `x` нестатическое поле класса
- `[=]` в C++20 **НЕ** захватывает `this` неявно
- `[this]`, `[&]`, `[&ref = x]` опасны, так как можно получить висячий указатель, 
  если лямбда переживёт объект
- `[*this]` захватывает копию всего объекта, поэтому `x += 3` меняет временную
   копию

### Висячие ссылки при захвате по ссылке <a id="lambda_capture_dangling_ref"></a>

Захват по ссылке **НЕ** продлевает жизнь переменной. Если лямбда переживёт
захваченный объект, обращение к нему - **UB** без единого предупреждения 
компилятора:

```c++
std::function<int()> MakeDangling() {
    int local = 42;
    return [&local] { return local; };
}

int main() {
    auto f = MakeDangling();
    std::cout << f() << '\n'; // UB
}
```

AddressSanitizer находит это сразу:

```txt
ERROR: AddressSanitizer: stack-use-after-return on address 0x...
READ of size 4 at 0x... thread T0
    #0 in operator() dangle.cpp:5
```

Захват по ссылке допустим, если лямбда точно **НЕ** живет дольше области
видимости сущности на которую ссылается. Для того, что сохраняется,
передаётся в другой поток или возвращается из функции, захват следует делать
по значению (`[=]`, `[x]`, `[p = std::move(p)]`) или передавать умные указатели
`std::weak_ptr`, `std::shared_ptr`.

### Generic Lambdas (C++14) <a id="generic_lambda"></a>

Начиная с C++14 появились generic lambdas, которые по сути представляют собой
функтор с шаблонным оператором вызова:

```c++
auto f = [](auto x) { return x + x; };
```