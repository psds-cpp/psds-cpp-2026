# Лекция 7. Шаблоны

1. [Шаблоны в C++](#templates)
1. [Шаблоны функций](#function_templates)
   - [Явное указание типа шаблона](#explicit_type_templates)
   - [Определение шаблона в заголовочном файле](#templates_in_headers)
1. [Шаблоны классов](#class_templates)
   - [Определение метода вне класса](#class_templates_outside_method)
   - [CTAD](#class_templates_ctad)
1. [Шаблоны псевдонимов (C++11)](#templates_aliases)
   - [Использование псевдонимов](#using_aliases)
1. [Шаблоны переменных (C++14)](#templates_variables)
1. [Параметры по умолчанию для шаблона](#default_template_params)
1. [Специализация шаблона](#templates_specialization)
   - [Выбор перегрузки](#templates_overload_resolution)
   - [Частичная специализация шаблона](#templates_partial_specialization)
   - [Запретить специализацию шаблона](#templates_delete_specialization)
1. [Явное инстанцирование](#templates_explicit_instantiation)
1. [Ленивое инстанцирование методов](#templates_lazy_instantiation)
1. [Зависимые имена](#templates_dependent_names)
1. [Шаблон в параметрах шаблона](#templates_in_templates_parameters)
1. [Non-type параметры шаблона](#templates_non_type_params)
   - [Использование `auto` в параметрах шаблона](#templates_non_type_auto)
1. [Вывод типов в шаблонах](#templates_type_deduction)
   - [Передача по значению `T`](#templates_type_deduction_T)
   - [Передача по значению `const T`](#templates_type_deduction_const_T)
   - [Передача по ссылке `T&`](#templates_type_deduction_T_ref)
   - [Передача по ссылке `const T&`](#templates_type_deduction_const_T_ref)
   - [Передача по указателю `T*`](#templates_type_deduction_T_ptr)
   - [Передача по указателю `const T*`](#templates_type_deduction_const_T_ptr)
   - [Правила свертки ссылок (схлопывания ссылок)](#reference_collapsing)
   - [Передача по rvalue ссылке `T&&`. Forwarding references](#forwarding_references)
   - [Идеальная передача (perfect forwarding)](#perfect_forwarding)
1. [Вывод типов с использованием `auto`](#type_deduction_auto)
   - [Использование `auto` в параметрах функции (C++20)](#auto_function_templates)
1. [Вывод типов с помощью `decltype`](#type_deduction_decltype)
1. [Variadic Template (C++11)](#variadic_templates)
   - [Рекурсивный вызов](#variadic_templates_recursive)
   - [Выражения свертки (fold expression, C++17)](#fold_expression)
   - [Прозрачная функция](#transparent_function)
1. [Условный оператор `if constexpr` (C++17)](#if_constexpr)


## Шаблоны в C++ <a id="templates"></a>

Язык C++ имеет статическую типизацию, поэтому на этапе компиляции должны быть 
известны типы сущностей языка. Безусловно, бывают ситуации, когда нужна функция, 
которая выглядит идентично за исключением только типов переменных.

```c++
void Swap(int& lhs, int& rhs) {
    int temp = lhs;
    lhs = rhs;
    rhs = temp;
}
```

Если нужно написать функцию для типа `double`, то приходится перегружать функцию,
копируя код, лишь изменяя типы.

```c++
void Swap(double& lhs, double& rhs) {
    double temp = lhs;
    lhs = rhs;
    rhs = temp;
}
```

Такая функция может потребоваться и для других типов, что конечно несколько удручает

```c++
void Swap(int& lhs, int& rhs);
void Swap(float& lhs, float& rhs);
void Swap(double& lhs, double& rhs);
void Swap(std::string& lhs, std::string& rhs);
```

В данном случае нарушается один из популярных принципов программирования - **DRY**
(Don't Repeat Yourself)

Специально для таких ситуаций язык C++ имеет шаблоны. Шаблон представляет собой
обобщенное описание кода какой-либо сущности C++.

Шаблон можно определить для следующих сущностей:

- функция
- класс
- псевдоним типа (C++11)
- переменная (C++14)
- концепт (C++20)

Синтаксис `template <typename T, typename Iter>`

- `template` - ключевое слово
- `<>` - внутри треугольных скобок, указываются параметры шаблона через запятую `,`
- `typename` - ключевое слово, после которого вводится имя обобщенного типа (также
  можно использовать эквивалентное слово `class`, но поскольку параметром может
  быть и встроенный тип, некоторые разработчики предпочитают `typename`).
- `T`, `Iter` - произвольные имена обобщенных типов, которые можно использовать в
  определении соответствующей сущности.

Поскольку язык C++ имеет статическую типизацию, то на этапе компиляции необходимо
знать все используемые типы. Встречая в коде использование шаблона, компилятор
генерирует на основе шаблона реализацию функции или класса для конкретного типа,
с которым используется шаблон. Такой процесс называется инстанцированием шаблона
(_template instantiation_).

Инстанцирование шаблона - это процесс генерации компилятором реального кода функции
или класса на основе описанного ранее шаблона путем подстановки в него конкретных
типов данных или значений.

## Шаблоны функций <a id="function_templates"></a>

Напишем для примера обобщенную (шаблонную) функцию `Swap`

```c++
template <typename T>
void Swap(T& lhs, T& rhs) {
    T temp = std::move(lhs);
    lhs = std::move(rhs);
    rhs = std::move(temp);
}
```
- не забудем про `std::move`, что сделает функцию более производительной
  для составных типов, поддерживающих семантику перемещения

Использование шаблонной функции может ничем **НЕ** отличаться от обычной функции

```c++
int x = 5, y = 10;
Swap(x, y); // compiler deduces T = int

std::string one = "one", two = "two";
Swap(one, two); // compiler deduces T = std::string
```

Компилятор сгенерирует две отдельные функции (инстанцирует шаблон для типа `int` и 
`std::string`, создаст экземпляр шаблона функции) схожие с представленными:

```c++
// pseudocode: 
void Swap<int>(int& lhs, int& rhs) {
    int temp = std::move(lhs);
    lhs = std::move(rhs);
    rhs = std::move(temp);
}
void Swap<std::string>(std::string& lhs, std::string& rhs) {
    std::string temp = std::move(lhs);
    lhs = std::move(rhs);
    rhs = std::move(temp);
}
```
- если шаблон есть, а его использования нет, то никаких функций сгенерировано 
  **НЕ** будет и код шаблона не попадет в объектный файл

### Явное указание типа шаблона <a id="explicit_type_templates"></a>

При выводе типов должно быть точное совпадение с шаблоном, неявные преобразования
аргументов **НЕ** рассматриваются. Рассмотрим следующий пример:

```c++
template <typename T>
T Min(T lhs, T rhs) {
    return (lhs < rhs) ? lhs : rhs;
}
```

В таком случае, компилятор не сможет вывести тип шаблона, если аргументы разные:

```c++
int xi = 5, yi = 10;
auto res_i = Min(xi, yi); // ok T = int

double xd = 2.5, yd = 4.0;  
auto res_d = Min(xd, yd); // ok T = double

int x = 3;
double y = 5.0;
auto res_e = Min(x, y); // compile error T = (int or double) ?
```

Но если один тип можно привести к другому, то можно явно указать параметр шаблона 
при вызове, тем самым подсказать компилятору какой тип необходимо использовать:

```c++
int x = 3;
double y = 5.5;
auto result_i = Min<int>(x, y); // ok T = int
auto result_d = Min<double>(x, y); // ok T = double
```
- в первом случае `double` будет приведен к `int`, а во втором наоборот

Сейчас параметр в функцию передается по значению, что может оказаться нежелательным,
поскольку вызовет копирование в случае тяжелого класса. К шаблону типа можно также
добавлять cv-квалификаторы и ссылки (уточнять тип). Поэтому стоит продумывать заранее 
с какими типами может использоваться шаблон:

```c++
template <typename T>
const T& Min(const T& lhs, const T& rhs) {
    return (lhs < rhs) ? lhs : rhs;
}
```
- теперь строки не будут копироваться

**ВАЖНО**. Результат нельзя сохранять в ссылку, если аргументы временные, так как
будет висячая ссылка.

```c++
const std::string& m = Min(std::string("b"), std::string("a")); // dangling reference
auto result = Min(std::string("b"), std::string("a")); // ok
```
Следует отметить, что тело шаблона накладывает ограничения на используемые типы.
Так в нашем случае для типа обязательно должен быть определен оператор `<`, чтобы
возможно было инстанцировать шаблон, а если такого оператора нет, то будет получена
ошибка компиляции.

В C++20 появились концепты, которые позволяют явно прописывать требования к типам.

### Определение шаблона в заголовочном файле <a id="templates_in_headers"></a>

Компилятор генерирует экземпляр шаблона в той единице трансляции, где шаблон
используется. Для этого ему нужно **определение** шаблона, а не только объявление.
Попробуем разделить шаблон, как обычную функцию, на _header_ и _cpp_:

```c++
// min.h
template <typename T>
T Min(T lhs, T rhs);
 
// min.cpp
#include "min.h"
template <typename T>
T Min(T lhs, T rhs) {
    return (lhs < rhs) ? lhs : rhs;
}
 
// main.cpp
#include "min.h"
int main() {
    return Min(3, 5);
}
```

На этапе линковки произойдет ошибка, так как ссылка на функцию не определена:

```txt
/usr/bin/ld: main.cpp:(.text+0x13): undefined reference to `int Min<int>(int, int)'
```
- при компиляции `main.cpp` определения нет, поэтому компилятор только вставляет вызов
  функции `Min<int>` и надеется, что его определит другая единица трансляции
- при компиляции `min.cpp` шаблон ни разу не используется, поэтому `Min<int>` **НЕ**
  генерируется
- в итоге ошибка возникает только на этапе линковки
 
Поэтому шаблоны, как правило, **целиком** определяют в заголовочном файле. 
Нарушения ODR при этом нет: одинаковые экземпляры из разных единиц трансляции 
разрешены, и линкер оставляет один. 

Если набор типов заранее известен, можно оставить определение в _cpp_, если [явно 
инстанцировать](#templates_explicit_instantiation) шаблон для нужных типов.

**ВАЖНО**. Даже неиспользуемый шаблон компилятор читает и проверяет. Шаблон
обрабатывается в два этапа (_two-phase name lookup_):

1. В точке определения проверяется синтаксис и всё, что **НЕ** зависит от параметров
   шаблона.
2. При инстанцировании проверяется то, что зависит от параметров.

```c++
template <typename T>
void Foo(T x) {
    UndeclaredFunc(x);  // ok: depends on T, checked at instantiation
}
 
template <typename T>
void Bar(T) {
    UndeclaredFunc();   // compile error: does not depend on T
}
```

- даже если `Bar` ни разу не вызывается, ошибка всё равно будет, так как отсутствует
  функция `UndeclaredFunc()`, **НЕ** зависящая от шаблонных параметров
- если `Foo` ни разу не вызывается, то ошибки нет, а если вызывается, то ошибка будет
  при инстанцировании, так как отсутствует функция `UndeclaredFunc(T)`

## Шаблоны классов <a id="class_templates"></a>

Шаблоны можно применять не только к функциям, но и к классам, на чем и построены
контейнеры стандартной библиотеки **STL**. Синтаксис объявления шаблонного класса
аналогичен.

```c++
template <typename T1, typename T2>
struct Pair {
    void Swap(Pair& other) noexcept;
    // ... other methods
    T1 first;
    T2 second;
};
```

Обратим внимание, что для типа `Pair` в аргументах метода `Swap` не нужно писать
`Pair<T1, T2>`, потому что работает механизм _injected-class-name_ (внедренное
имя класса). Поскольку мы находимся внутри области видимости класса, то компилятор
автоматически подставит параметры шаблона при инстанцировании класса. Это так 
называемый синтаксический сахар, который позволяет избежать ошибок в написании типа.

До C++17 компилятор **НЕ** мог вывести параметры шаблона класса, поэтому их всегда 
указывали явно в `<>`. С C++17 появился вывод по аргументам конструктора 
([CTAD](#class_templates_ctad)).

### Определение метода вне класса <a id="class_templates_outside_method"></a>

Для определения методов вне класса необходимо повторить шаблон и указать `Pair<T1, T2>`,
чтобы показать в какой области видимости метод `Swap`, в самих параметрах функции
уже можно не указывать, так как находясь внутри области видимости класса снова 
действует _injected-class-name_.

```c++
template <typename T1, typename T2>
void Pair<T1, T2>::Swap(Pair& other) noexcept {
    // some code
}
```

Если метод шаблонный, то при определении вне класса придется дважды указывать
`template`:

```c++
template <typename T> class SomeClass {
    const T& source_;
public:
    template <typename R> 
    R Method();
};

template <typename T>
template <typename R>
R SomeClass<T>::Method() {
    R result = source_.template Method<R>();
    return result;
}
```

### CTAD <a id="class_templates_ctad"></a>

В C++17 появился CTAD (Class Template Argument Deduction) - вывод типа для шаблонов
класса. Но он работает с ограничениями. 

Если у класса есть конструктор, по которому можно вывести параметр шаблона, то 
компилятор выводит тип из аргументов конструктора при создании объекта.

```c++
template <typename T>
class Box {
public:
    explicit Box(T value) : value_(std::move(value)) {}
    const T& Get() const { return value_; }
private:
    T value_;
};

Box<int> b1(42);  // before C++17
Box b2(42);       // C++17: Box<int>
Box b3 = b2;      // Box<int>, copy ctor
```

Компилятор неявно создает _deduction guides_ (правила вывода типа) для конструкторов
примерно таким образом:

```c++
template <typename T>
Box(T) -> Box<T>;
```

Можно написать свои правила вывода. Они записываются вне класса, в той же области
видимости, что и шаблон:

```c++
Box(const char*) -> Box<std::string>;
Box(char) -> Box<int>;

Box str("String"); // Box<std::string> 
Box ci('a');       // Box<int> 
Box<char> ch('a'); // Box<char> 
```
- без правила для строки тип `T` вывелся бы как `const char*`, и `Box` хранил бы
  указатель на литерал
- если тип указывается явно, то написанные правила не применяются, то есть
  `Box<char> b('a')` хранит символ типа `char`

Начиная с C++20, CTAD работает для шаблонов псевдонимов и агрегатов.

```c++
Pair<std::string, int> p_default;
Pair p{std::string("a"), 1};
```

Часто параметры шаблона указывают **явно**, а не полагаются на CTAD,
так тип виден при чтении кода.

## Шаблоны псевдонимов (C++11) <a id="templates_aliases"></a>

В C++11 появились шаблоны для псевдонимов `using`.

В этом большое преимущество `using` перед `typedef`, который **НЕ** может быть
шаблонным.

Можно получить псевдоним для типа шаблонной функции или класса:

```c++
template <typename T>
using Func = T(*)(T, T);

template <typename T>
using Vec = std::vector<T>;

template <typename T>
using NameToValue = std::map<std::string, T>;

template <typename T>
using Ptr = std::unique_ptr<T>;
```

### Использование псевдонимов <a id="using_aliases"></a>

Синтаксис псевдонимов:

```c++
typedef int Currency;
using Currency = int;
```

Вспомним зачем нужны псевдонимы. Наиболее часто можно встретить использование
псевдонимов там, где хочется получить короткое понятное (со смысловой нагрузкой)
имя, вместо длинного типа контейнера, умного указателя или итератора:

```c++
using t_sp_controller = std::shared_ptr<ScmController>;
using t_cit_names = std::vector<std::string>::const_iterator;
using t_name_to_info = std::unordered_map<std::string, std::string>;
```
- имена бывают ещё более длинными

Конечно, не стоит этим злоупотреблять, так как сразу увидев тип, используемый
контейнер, значительно проще вспомнить какие можно вызывать методы для работы
с переменной данного типа.

Также, псевдонимы удобно использовать, когда есть вероятность того, что в будущем
тип может поменяться, например, сейчас данные хранятся в виде вектора байт
`std::vector<uint8_t>`, но пока это только набросок решения и в будущем может быть
использован либо другой контейнер (`std::deque`), либо другой тип (`char`).

```c++
using t_raw_data = std::vector<uint8_t>;
```
- можно и `raw_data_t`, всё зависит от стайлгайда

Использование псевдонима позволит отличить вектор байт в какой-то функции от
вектора байт, который скрывает сырые данные в определенном порядке. Что позволит
легко изменить тип конкретно для наших сырых данных в одном месте и не думать
лишний раз относится ли появление в какой-то функции `std::vector<uint8_t>`
к сырым данным.

Кроме того, псевдонимы используются для функций:

```c++
using FuncCalc = double(*)(double, double);
typedef double(*FuncCalc)(double, double);
```
- в данном случае `using` уже приятнее

В стандартной библиотеке с C++14 применяется для типов:

```c++
template <typename T>
using remove_reference_t = typename remove_reference<T>::type;
```

## Шаблоны переменных (C++14) <a id="templates_variables"></a>

В C++14 появилась возможность создавать шаблоны переменных. Обычно используется
для констант времени компиляции.

```c++
template <typename T>
constexpr T max_value = std::numeric_limits<T>::max();

template<typename T>
constexpr T pi = static_cast<T>(3.1415926535897932385L);
```

Как правило, переменные помечены ключевым словом `constexpr`.

Шаблоны позволяют на этапе компиляции вычислять свойства типов и выбирать 
поведение программы в зависимости от типа. Это называется метапрограммированием.

Например, можно определить является ли тип указателем.
До C++14 для аналогичных целей использовали структуру со статическим полем.

```c++
template <typename T>
struct is_pointer {
    static constexpr bool value = false;
};

template <typename T>
struct is_pointer<T*> {
    static constexpr bool value = true;
};
```
- базовый шаблон помечается `false`, а частичная специализация, отвечающая
  требованиям `true`

Использование:

```c++
is_pointer<int*>::value // true
is_pointer<int>::value  // false
```

Похожим образом реализованы шаблоны из заголовочного файла `<type_traits>`

Начиная с C++14 можно создать непосредственно шаблоны переменной:

```c++
template <typename T>
constexpr bool is_pointer_v = false;

template <typename T>
constexpr bool is_pointer_v<T*> = true;
```

Использование несколько упростилось:

```c++
is_pointer_v<int*>   // true
is_pointer_v<int>    // false
```

В C++17 в стандартную библиотеку добавлены хэлперы в виде шаблонных переменных.
Поскольку Legacy код тоже должен работать, это сделано через соответствующие
шаблонные структуры:

```c++
template <typename T>
inline constexpr bool is_integral_v = is_integral<T>::value;
```

В современном C++ принято использовать варианты оканчивающиеся на `_v`, `_t`.

Примеры из стандартной библиотеки:

```c++
std::is_integral_v<int>;     // true
std::is_same_v<int, double>; // false
```

Такие проверки свойств типов используются в [`if constexpr`](#if_constexpr)
и в приеме SFINAE (Substitution Failure Is Not An Error — неудачная 
подстановка типа в шаблон не ошибка), который возможно будет расмотрен отдельно.

## Параметры по умолчанию для шаблона <a id="default_template_params"></a>

Можно указывать параметры шаблона по умолчанию через `=`.

Аналогично параметрам по умолчанию для аргументов функции, параметры по умолчанию
для шаблона можно указывать справа налево.

```c++
template <typename T, typename Allocator = std::allocator<T>>
class Vector {};
```

Эта возможность широко применена в стандартной библиотеке:

- В контейнерах есть параметр по умолчанию для аллокатора.
- У умных указателей есть стандартный удалитель.
- У адапторов есть параметр по умолчанию для используемого контейнера.

Начиная с C++11 параметр по умолчанию возможно задать для шаблона функции

```c++
template <typename T = int>
T Make() { return T{}; }
```

## Специализация шаблона <a id="templates_specialization"></a>

Может возникнуть ситуация, когда возникает необходимость изменить тело функции для
определенного типа, например, для строки в реализации хочется сравнивать только размер
или сравнивать строки другим способом (**НЕ** лексикографически). Шаблон можно
специализировать для определенного типа.

Специализация шаблона - версия шаблона для определенного типа.

Следовательно, можно дать более короткое определение для инстанцирования.
Инстанцирование - процесс порождения экземпляра специализации шаблона.

Специализация шаблона для типа `std::string`

```c++
template <>
const std::string& Min<std::string>(const std::string& lhs, const std::string& rhs) {
    return (lhs.size() < rhs.size()) ? lhs : rhs;
}
```

Может возникнуть желание написать обычную перегрузку функции и так тоже можно:

```c++
const std::string& Min(const std::string& lhs, const std::string& rhs);
```

Теперь компилятор будет вызывать данную перегрузку при использовании `Min` для строки.
Но это уже **НЕ** шаблон, это перегрузка. Поэтому если вызывается другая шаблонная
функция, которая внутри себя использует шаблон `Min<T>`, то при вызове для 
`std::string` будет использоваться инстанцированный шаблон, перегрузка **НЕ** может
быть вызвана.

Перегрузка шаблонной функции может также быть шаблоном, например с большим количеством
параметров:

```c++
template <typename T>
const T& Min(const T& a, const T& b, const T& c) {
    return Min(Min(a, b), c);
}
```

### Выбор перегрузки <a id="templates_overload_resolution"></a>

При вызове `Min(a, b)` компилятору необходимо найти подходящую функцию. Для этого
компилятор действует следующим образом:

1. Находит все функции и шаблоны функций с именем `Min`.
2. Для каждого шаблона выводит параметры. Если вывод не удался, шаблон отбрасывается
   (это не ошибка).
3. Среди обычных функций и выведенных экземпляров шаблонов выбирает лучшую по
   преобразованиям аргументов, как при обычной перегрузке.
4. При равенстве обычная функция лучше экземпляра шаблона, а более специализированный
   шаблон лучше более общего.
5. Только если выбран шаблон, проверяется, нет ли у него явной специализации для
   выведенных типов. Если есть, вызывается специализация.

Отсюда важное следствие: явная специализация **НЕ** участвует в выборе перегрузки,
она лишь подменяет тело уже выбранного шаблона.

```c++
std::string a = "aaa", b = "b";
Min(a, b);              // overload for std::string
Min<std::string>(a, b); // template is required -> specialization
```

Упрощенно:

- побеждает функция с лучшими преобразованиями аргументов, шаблон это или нет
- при одинаковых преобразованиях обычная функция лучше шаблона, а более
  специализированный шаблон лучше более общего
- явная специализация в выборе **НЕ** участвует

Поэтому для функций обычно предпочитают перегрузку, а явную специализацию используют
для шаблонов классов и переменных.

### Частичная специализация шаблона <a id="templates_partial_specialization"></a>

Частичная специализация **НЕ** разрешена для функций, но разрешена для классов

- Должна быть действительно менее общей, чем шаблон общего вида
- Объявлена после шаблона общего вида и до первого использования

```c++
template <typename T, typename U> class SomeClass {};
// частичные специализации
template <typename T> class SomeClass<T, T> {};               // (1)
template <typename T> class SomeClass<T, double> {};          // (2)
template <typename T, typename U> class SomeClass<T*, U*> {}; // (3)
```

Может возникать неоднозначность выбора частичных специализаций. Компилятор выбирает
самую специализированную из подходящих специализаций. Если подходят несколько, 
и ни одна **НЕ** специальнее другой, будет ошибка компиляции 
(_ambiguous template instantiation_):

```c++
SomeClass<int*, int*> a;     // compile error
SomeClass<double, double> b; // compile error
```
- `SomeClass<int*, int*> a` - подходит (1) при `T = int*` и (3) при `T = U = int`
- `SomeClass<double, double> b` - подходит (1) при `T = double` и (2) при `T = double`
- неоднозначность устраняется еще одной, более специализированной частичной
  специализацией: `<T*, T*>` для первого случая и `<double, double>` (явная
  специализация) для второго

Частичная специализация может быть более специальной, и иметь больше
шаблонных параметров:

```c++
template <typename T> class SomeClass {};
template <typename R, typename Arg> class SomeClass<R(Arg)> {}; // like std::function
```

Частичная специализация для указателя `is_pointer` показана 
[ранее](#templates_variables).

### Запретить специализацию шаблона <a id="templates_delete_specialization"></a>

Иногда нужно запретить использование шаблона с определенным типом.

Для шаблона функции начиная с C++11 можно объявить удаленную специализацию:

```c++
template <typename T>
void Process(T value);

template <>
void Process<double>(double) = delete;

Process(1);    // ok
Process(1.0);  // compile error: use of deleted function
```

Аналогично работает удаленная перегрузка обычной функции:

```c++
void Only(int value);
void Only(double) = delete;
```

Для шаблона класса `= delete` **НЕ** применяется, это синтаксис только для функций.
Следующий код **НЕ** компилируется:

```c++
template <>
class SomeClass<double> = delete;  // compile error
```

Вместо этого можно объявить специализацию без определения. Тогда объект такого типа
создать нельзя, так как тип неполный (incomplete type):

```c++
template <typename T>
class SomeClass {};

template <>
class SomeClass<double>;

SomeClass<double> obj;  // compile error: incomplete type
```

Второй способ — использование `static_assert` в теле шаблона. Он дает понятное
сообщение при ошибке компиляции:

```c++
template <typename T>
class SomeClass {
    static_assert(!std::is_same_v<T, double>, "SomeClass<double> is not allowed");
};
```
- с C++17 сообщение в `static_assert` можно не писать


Третий способ — ограничение `requires` (C++20). Подробно рассматриваться не будет.

## Явное инстанцирование <a id="templates_explicit_instantiation"></a>

Шаблоны инстанцируются неявно при первом использовании (implicit instantiation).

Явное инстанцирование (explicit instantiation) позволяет принудительно создать
экземпляр шаблона в единице трансляции (явное определение инстанцирования) или,
наоборот, сообщить компилятору, что экземпляр создан где-то ещё (явное объявление
инстанцирования, C++11).

Явное инстанцирование следует правилу **ODR** - должно быть единственным в программе.

Синтаксис для функций:

```c++
template int Min<int>(int, int); // explicit instantiation
```

Синтаксис для классов:

```c++
template class Vector<int>; // explicit instantiation
```
- но программа не вправе явно инстанцировать шаблон стандартной библиотеки,
  если аргументы не содержат пользовательского типа (хотя `std::vector<int>`
  компилируется)

Можно отдельно инстанцировать метод класса:

```c++
template void SomeClass<int>::SomeMethod();
```

Подавить неявное инстанцирование в текущей единице трансляции можно, добавив
ключевое слово `extern` (C++11):

```c++
extern template int Min<int>(int, int);
extern template class SomeClass<int>;
```

Как правило, `extern template` помещают в _header_, а единственное явное
инстанцирование — в _cpp_ файл реализации. Что позволяет уменьшить время компиляции,
поскольку `extern template` шаблон инстанцируется заново в каждой единице трансляции,
где используется, а линкер потом оставляет одну копию, отбрасывая дубликаты.

Пометка `extern template` **НЕ** запрещает использовать шаблон с этим типом, а 
только сообщает, что экземпляр создан в другой единице трансляции. Как запретить
использование шаблона с типом, показано в [соответствующем разделе](#templates_delete_specialization).

Как правило запрет явного инстанцирования помещают в _header_, а единственное
явное инстанцирование помещают в _cpp_ файл реализации. Что позволяет уменьшить
время компиляции, когда шаблоны инстанцируются неявно в разных единицах трансляции
и затем линкер оставляет одну копию, отбрасывая дубликаты.

**** явного инстанцирования **НЕ** является полным запретом инстанцирования
данного шаблона с определенным типом. Для запрета инстанцирования используется
удаление специализации шаблона.

Правила инстанцирования:

- Явное инстанцирование после полного определения шаблона
- Явное инстанцирование единожды в программе
- Явная специализация единожды в программе
- Явное инстанцирование должно быть после явной специализацией

## Ленивое инстанцирование методов <a id="templates_lazy_instantiation"></a>

При инстанцировании шаблона класса создаются **объявления** всех методов, но
**определения** — только тех методов, которые используются.

```c++
template <typename T>
struct Wrapper {
    T value;
    void Print() const { std::cout << value << '\n'; }
    void Sort() { std::sort(value.begin(), value.end()); }
};

Wrapper<int> w{5};
w.Print();  // ok
// w.Sort(); // compile error: int has no begin()
```
- `Wrapper<int>` компилируется, хотя тело `Sort()` для `int` некорректно
  
На этом построена стандартная библиотека. Например, для `std::map` с типом значения
без конструктора по умолчанию можно использовать все методы, кроме `operator[]`:

```c++
struct NoDefault {
    explicit NoDefault(int) {}
};

std::map<int, NoDefault> m;
m.emplace(1, NoDefault(1));  // ok
m.at(1);                     // ok
m[2];                        // compile error: NoDefault() is required
```
- ошибка компиляции возникает, поскольку `operator[]` в случае отсутствия ключа должен 
  будет создать ключ со значением по умолчанию, а конструктор по умолчанию `NoDefault()`
  отсутствует в структуре

**ВАЖНО**. Явное определение инстанцирования `template class Wrapper<int>;`
инстанцирует **все** методы, и для `Wrapper<int>` будет ошибка в `Sort`.

## Зависимые имена <a id="templates_dependent_names"></a>

Зависимое имя - имя, которое зависит от параметров шаблона

```c++
struct TypeWithType {
    using value_type = int;
    static const int value = 18; 
};

template <typename T>
struct Ptr {
    typename T::value_type* ptr; 
};

Ptr<TypeWithType> a;
```

```c++
template <typename Container>
struct It {
    typename Container::const_iterator it;
};

It<std::vector<int>> it;
```

Компилятор, встречая зависимое имя от шаблона **НЕ** знает, является оно типом
или именем переменной.

Нужно писать `typename` всегда, когда происходит обращение к зависимому имени,
которое должно быть интерпретировано как тип.

```c++
template <typename Container>
void PrintElements(const Container& cont) {
    typename Container::const_iterator it = cont.begin(); 
    for (; it != cont.end(); ++it) {
        std::cout << *it << std::endl;
    }
}

std::vector<int> vec = {1, 2, 3};
std::list<double> lst = {1.1, 2.2, 3.3};

PrintElements(vec);  // Container = std::vector<int>
PrintElements(lst);  // Container = std::list<double>
```

Если нужно обратиться к зависимому имени, которое является шаблоном, то 
добавляется ещё ключевое слово `template` при обращении к шаблону

```c++
template <typename T>
struct Outer {
    template <typename U>
    struct Inner {
        U value;
    };
};

template <typename T>
void process() {
    typename Outer<T>::template Inner<int> obj;
    obj.value = 18;
}
```

Без ключевого слова `template` компилятор считает зависимое имя после `.` или `->`
переменной или функцией, а `<` — оператором «меньше»:

```c++
struct Processor {
    template <size_t N, typename U>
    void Process(U value) {
        for (size_t i = 0; i < N; ++i) {
            std::cout << value << ' ';
        }
    }
};

template <typename T>
void Run(T& processor) {
    //processor.Process<3>(42);         // compile error
    processor.template Process<3>(42);  // ok
}

Processor p; 
p.Process<3>(18); // ok
```
- внутри `Run` имя `Process` зависимое, поэтому необходимо `template`
- вне шаблона тип известен и вызов `p.Process<3>(18)` корректен

## Шаблон в параметрах шаблона <a id="templates_in_templates_parameters"></a>

Параметром шаблона можно указать сам шаблон (template template parameter).

```c++
template <template <typename...> typename Container, typename T>
void Print(const Container<T>& cont);
```
- до C++17 вместо `typename` перед `Container` можно было использовать
  только `class`, то есть `template <typename...> class Container`
- у большинства контейнеров STL два параметра: тип элемента и аллокатор.
  Поэтому до C++17 передать `std::vector` в параметр `template <typename> class C`
  было нельзя, нужен был пакет `typename...` или ровно два параметра
  `template <typename, typename> class C`
- с C++17 при сопоставлении учитываются значения по умолчанию у параметров
  шаблона, поэтому `std::vector` подходит и для `template <typename> typename C`.

Например, можно написать адаптер `Stack`, используя существующий контейнер:

```c++
template <typename T, template <typename...> typename Container = std::deque>
class Stack {
public:
    void Push(const T& value) { data_.push_back(value); }
    const T& Top() const { return data_.back(); }
private:
    Container<T> data_;
};
 
Stack<int> s1;               // Container<T> = std::deque<int>
Stack<int, std::vector> s2;  // Container<T> = std::vector<int>
```

## Non-type параметры шаблона <a id="templates_non_type_params"></a>

Шаблон может принимать не только типы, но и параметры-значения,
которые представляют собой значения известные на этапе компиляции:

- Интегральные типы
- Указатели, указатели на члены
- Ссылки, ссылки на массивы
- Перечисления
- `std::nullptr_t` (C++11)
- `auto` (C++17)
- Числа с плавающей точкой (C++20)
- Структурные типы (C++20), у которых все поля и базовые классы _public_ и
  **НЕ** _mutable_.   При этом всем поля и поля всех базовых классов тоже
  структурные типы или массивы

```c++
template <typename T, size_t N>
class Array {
public:
    size_t Size() const { return N; }
    T& operator[](size_t index) { return data_[index]; }
    // ... other methods
private:
    T data_[N]; // N is known in compile time
};
```

### Использование `auto` в параметрах шаблона <a id="templates_non_type_auto"></a>

Начиная с C++17 можно использовать `auto` для вывода типа _non-type_ параметра

```c++
template <typename T, auto N>
class Array {
    // ...
};

int main() {
    Array<int, 10> a1;      // N has type = int
    Array<int, 10ull> a2;   // N has type = unsigned long long
}
```

## Вывод типов в шаблонах <a id="templates_type_deduction"></a>

Чрезвычайно важно понять как действует вывод типов в шаблонах.

### Передача по значению `T` <a id="templates_type_deduction_T"></a>

Шаблон, имеющий аргумент типа `T`, принимает аргумент по значению

```c++
template <typename T>
void func(T arg);
```

При этом действуют следующие правила:

- Срезаются ссылки (отбрасываются)
- Срезаются верхнеуровневые cv-квалификаторы
- Происходит array-to-pointer преобразование для массивов
- Происходит преобразование function-to-pointer для функций

```c++
int val = 18;
int& ref = val; 
const int cval = val;
const int& cref = val;
const int&& crref = 18;

func(val);        // T -> int
func(ref);        // T -> int
func(cval);       // T -> int
func(cref);       // T -> int
func(crref);      // T -> int
func(18);         // T -> int

int* ptr = &val;
const int* ptr_c = &val;
const int* const cptr_c = &val;
int arr[5];
void f();

func(ptr);        // T -> int*
func(ptr_c);      // T -> const int*
func(cptr_c);     // T -> const int*
func(arr);        // T -> int*
func(f);          // T -> void(*)()
```

### Передача по значению `const T` <a id="templates_type_deduction_const_T"></a>

Шаблон, имеющий аргумент типа `const T`, принимает аргумент по значению
с квалификатором `const`

```c++
template <typename T>
void func(const T arg);
```

Правила вывода типов аналогичны `T`, но после вывода добавляется верхнеуровневый
`const`. При передаче указателя получится, что константным станет указатель!

Главная идея в том, что `const` применяется к выведенному типу `T` и если вывелся
указатель, то константным становится указатель

```c++
int& ref = val; 

func(ref);        // T -> int, const T -> const int

int* ptr = &val;
const int* ptr_c = &val;
const int* const cptr_c = &val;
int arr[5];
void f();

func(ptr);        // T -> int*, const T -> int* const
func(ptr_c);      // T -> const int*, const T -> const int* const
func(cptr_c);     // T -> const int*, const T -> const int* const
func(arr);        // T -> int*, const T -> int* const
func(f);          // T -> void(*)(), const T -> void(* const)()
```

Следует отметить, что такой шаблон как правило бесполезен

### Передача по ссылке `T&` <a id="templates_type_deduction_T_ref"></a>

Шаблон принимает аргумент по ссылке

```c++
template <typename T>
void func(T& arg);
```

При этом действуют следующие правила:

- Параметр `T` выводится без ссылки, но `T&` имеет ссылку
- CV-квалификаторы не отбрасываются
- Массивы **НЕ** преобразуются к указателю
- Функции **НЕ** преобразуются к указателю на функцию

```c++
int val = 18;
int& ref = val; 
const int cval = val;
const int& cref = val;
const int&& crref = 18;

func(val);        // T -> int, T& -> int&
func(ref);        // T -> int, T& -> int&
func(cval);       // T -> const int, T& -> const int&
func(cref);       // T -> const int, T& -> const int&
func(crref);      // T -> const int, T& -> const int&
func(18);         // compile error

int* ptr = &val;
const int* ptr_c = &val;
const int* const cptr_c = &val;
int arr[5];
void f();

func(ptr);        // T -> int*, T& -> int*&
func(ptr_c);      // T -> const int*, T& -> const int*&
func(cptr_c);     // T -> const int* const, T& -> const int* const&
func(arr);        // T -> int[5], T& -> int(&)[5]
func(f);          // T -> void(), T& -> void(&)()
```

### Передача по ссылке `const T&` <a id="templates_type_deduction_const_T_ref"></a>

Шаблон принимает аргумент по ссылке с квалификатором `const`

```c++
template <typename T>
void func(const T& arg);
```

Важно понимать, что `const` применяется также к выведенному типу.

Рассмотрим пример с указателем.

```c++
template <typename T>
void func(const T& ptr)
{
    *ptr = 10;
}

int val = 18;
int* ptr = &val;
func(ptr);
```
- Такой код скомпилируется и значение `val` изменится, так как `T` выведется в
  тип `int*`, и применится константность к указателю `int* const`

```c++
template <typename T>
void func(const T& ptr)
{
    ptr = nullptr;
}

int val = 18;
int* ptr = &val;
func(ptr);
```
- Такой код **НЕ** скомпилируется, ошибка будет говорить о том, что нельзя
  присваивать значение _read-only_ объекту

Подытожим по примеру:

```c++
int val = 18;
int& ref = val; 
const int cval = val;
const int& cref = val;
const int&& crref = 18;

func(val);        // T -> int, const T& -> const int&
func(ref);        // T -> int, const T& -> const int&
func(cval);       // T -> int, const T& -> const int&
func(cref);       // T -> int, const T& -> const int&
func(crref);      // T -> int, const T& -> const int&
func(18);         // T -> int, const T& -> const int&

int* ptr = &val;
const int* ptr_c = &val;
const int* const cptr_c = &val;
int arr[5];
void f();

func(ptr);        // T -> int*, const T& -> int* const&
func(ptr_c);      // T -> const int*, const T& -> const int* const&
func(cptr_c);     // T -> const int*, const T& -> const int* const&
func(arr);        // T -> int[5], const T& -> const int(&)[5]
func(f);          // T -> void(), const T& -> void(&)()
```

### Передача по указателю `T*` <a id="templates_type_deduction_T_ptr"></a>

Шаблон принимает аргумент по указателю. Аргумент не имеет ссылки, поэтому
передается копия указателя. Таким образом внешний указатель нельзя изменить

```c++
template <typename T>
void func(T* arg);
```

Принимается адрес для переменных или непосредственно указатель.

При этом действуют следующие правила:

- параметр `T` выводится без указателя (снимается один уровень косвенности),
  но `T*` является указателем. При передаче указателя на указатель `T` = `T*`,
  тогда `T*` = `T**`
- cv-квалификаторы под указателем не отбрасываются
- массив преобразуется к указателю на первый элемент, функция — к указателю на функцию

```c++
func(ptr);        // T -> int,        T* -> int*
func(ptr_c);      // T -> const int,  T* -> const int*
func(cptr_c);     // T -> const int,  T* -> const int*
func(&val);       // T -> int,        T* -> int*
func(arr);        // T -> int,        T* -> int*
func(f);          // T -> void(),     T* -> void(*)()

int** pptr = &ptr;
func(pptr);       // T -> int*,       T* -> int**
```

### Передача по указателю `const T*` <a id="templates_type_deduction_const_T_ptr"></a>

Шаблон принимает аргумент по указателю. Аргумент не имеет ссылки, поэтому
передается копия указателя. Таким образом внешний указатель нельзя изменить

```c++
template <typename T>
void func(const T* arg);
```

Будет ошибка при передаче функции:

```c++
void f();
func(f);          // compile error 
// template argument deduction/substitution failed:
// types ‘const T’ and ‘void()’ have incompatible cv-qualifiers
```

### Правила свертки ссылок (схлопывания ссылок) <a id="reference_collapsing"></a>

В обычных функциях, если в качестве типа принимается `&&`, то вызов разрешен
от временных объектов, а если `&`, то от _lvalue_.

Но при написании шаблонной функции хочется, чтобы обобщенная функция работала
бы как с _rvalue_ объектом, так и с _lvalue_ объектом, в зависимости от того,
что передается в функцию. И когда функция имеет несколько параметров не было бы
необходимости писать множество перегрузок для комбинаций `&&` и `&` у разных
параметров.

В контексте вывода типов ссылки сворачиваются (reference collapsing) и
левая ссылка выигрывает, если она есть

| Inner | Outer | Result |
| --- | --- | --- |
| T&    | T&    | T&     |
| T&    | T&&   | T&     |
| T&&   | T&    | T&     |
| T&&   | T&&   | T&&    |

### Передача по rvalue ссылке `T&&`. Forwarding references <a id="forwarding_references"></a>

Когда появляется контекст вывода типов, то rvalue ссылка `&&` имеет особое поведение.
Такую ссылку стали называть универсальной ссылкой или _forwarding reference_.

```c++
template <typename T>
void func(T&& x);
```
- есть контекст вывода типа

**НЕ** путать с обычной функцией принимающей rvalue ссылку:

```c++
void func(int&& x);
```
- нет контекста вывода и соответствующих правил

Наличие `T&&` в контексте вывода заставляет компилятор выводить в соответствии
с _reference collapsing_:

- `T&` для _lvalue_
- `T&&` для _rvalue_

Правило вывода:

- если аргумент _lvalue_, то `T` выводится как `U&`, тип аргумента схлопывается в `U&`
- если аргумент _rvalue_, то `T` выводится как `U`, тип аргумента становится `U&&`
- массивы/функции **НЕ** деградируют до указателя, потому что тип аргумента ссылка

```c++
int val = 18;
int& ref = val;
const int cval = val;
const int& cref = val;
const int&& crref = 18;

func(val);        // T -> int&,        T&& -> int&
func(ref);        // T -> int&,        T&& -> int&
func(cval);       // T -> const int&,  T&& -> const int&
func(cref);       // T -> const int&,  T&& -> const int&
func(crref);      // T -> const int&,  T&& -> const int&
func(18);         // T -> int,         T&& -> int&&

int* ptr = &val;
const int* ptr_c = &val;
const int* const cptr_c = &val;
int arr[5];
void f();

func(ptr);        // T -> int*&,              T&& -> int*&
func(ptr_c);      // T -> const int*&,        T&& -> const int*&
func(cptr_c);     // T -> const int* const&,  T&& -> const int* const&
func(arr);        // T -> int(&)[5],          T&& -> int(&)[5]
func(f);          // T -> void(&)(),          T&& -> void(&)()
```

Важно отметить, что если `T&&` уточнен квалификатором, например `const T&&`,
то это уже **НЕ** forwarding reference, а обычная rvalue-ссылка на константу:
вывод типа `T` происходит, но _lvalue_ передать нельзя.

### Идеальная передача (perfect forwarding) <a id="perfect_forwarding"></a>

Идеальная (прямая) передача (perfect forwarding) - это механизм, позволяющий
шаблонной функции-обертке передавать аргументы другой функции, сохраняя их
категорию (_lvalue/rvalue_) и квалификаторы (_const/volatile_)

Рассмотрим следующую обертку над функцией

```c++
template<typename T>
void Wrapper(T&& param) {
    Process(param);  // param is lvalue = Process(int&)
}
```

Даже когда прием происходит по универсальной ссылке, далее при вызове
функции `Process` от принятой переменной будет вызов как от _lvalue_, 
даже если вызов `Wrapper` был от _rvalue_

Для передачи нужного аргумента есть специальная функция `std::forward`

```c++
template<typename T>
void Wrapper(T&& param) {
    Process(std::forward<T>(param));
}
```

```c++
template<typename T>
T&& forward(std::remove_reference_t<T>& arg) noexcept {
    return static_cast<T&&>(arg);
}

template<typename T>
T&& forward(std::remove_reference_t<T>&& arg) noexcept {
    static_assert(!std::is_lvalue_reference<T>::value, "bad forward");
    return static_cast<T&&>(arg);
}
```

Отличие от `std::move` в том, что `std::move` всегда выдает _xvalue_

```c++
template<typename T>
std::remove_reference_t<T>&& move(T&& arg) noexcept {
    return static_cast<std::remove_reference_t<T>&&>(arg);
}
```

Что из себя представляет `remove_reference_t` - это псевдоним для типа

```c++
template<typename T> struct remove_reference { using type = T; };
template<typename T> struct remove_reference<T&> { using type = T; };
template<typename T> struct remove_reference<T&&> { using type = T; };

template<typename T> 
using remove_reference_t = typename remove_reference<T>::type;
```

Таким образом, `std::move` - безусловное приведение к _rvalue_, в то время
`std::forward` - при условии, что исходный аргумент был _rvalue_.

## Вывод типов с использованием `auto` <a id="type_deduction_auto"></a>

Вывод типа с использованием ключевого слова `auto` работает аналогично
выводу типа шаблонов:

- если `auto` не уточнен ссылкой или cv-квалификатором, то ссылки и 
  верхнеуровневые cv-квалификаторы срезаются
- если `auto&`, то ссылка и cv-квалификаторы не срезаются
- если `auto&&`, то работает как forwarding reference 

Важной особенностью для `auto`, что при инициализации посредством `{}`
через `=` будет выведен `std::initializer_list<T>`

```c++
auto x = {5}; // std::initializer_list<int>
```

В C++14 разрешено указывать `auto` в качестве возвращаемого значения,
вывод типа работает аналогично выводу типов в шаблонах.

### Использование `auto` в параметрах функции (C++20) <a id="auto_function_templates"></a>

В C++20 `auto` разрешено писать в параметрах функции. Такая функция 
представляет собой сокращенную запись шаблона (_abbreviated function
template_):

```c++
void Print(const auto& value) {
    std::cout << value;
}
 
// equivalent:
template <typename T>
void Print(const T& value) {
    std::cout << value;
}
```

Каждое `auto` в параметрах функции - отдельный параметр шаблона:

```c++
void Print(const auto& value, const auto& info) {
    std::cout << value << ": " << info;
}
 
// equivalent:
template <typename T1, typename T2>
void Print(const T1& value, const T2& info) {
    std::cout << value << ": " << info;
}
```

Такая функция — шаблон, поэтому её тоже определяют в заголовочном файле.

## Вывод типов с помощью `decltype` <a id="type_deduction_decltype"></a>

Ключевое слово `decltype` необходимо для получения типа от имени переменной или
выражения, в отличие от `auto` почти не режет типы.

Необходимо для получения типа во время компиляции. Можно подставлять там, где
ожидается тип

- `decltype(name)` - тип с которым объявлено имя переменной
- `decltype(lvalue)` - тип выражения + левая ссылка `&`
- `decltype(xvalue)` - тип выражения + правая ссылка `&&`
- `decltype(prvalue)` - тип выражения

```c++
int a[10];
decltype(a[0]) b = a[0]; // -> int& b = a[0];

int x = 18;
// x is name, (x) is expression
decltype(x) c = x; // -> int c = x;
decltype((x)) d = x; // -> int& d = x; 

decltype(std::move(x)) e = 1; // xvalue expr -> int&&
decltype(x + 0) f; // prvalue expr -> int
```

```c++
struct Point { int x, y; };
Point porig {1, 2};
const Point& p = porig;
decltype(p.x) x = 0; // int x or const int& x ? -> int
decltype((p.x)) y = 0; // -> const int& y =0;
```

Чтобы узнать, какой тип выводит `decltype`, можно написать простую шаблонную
структуру, приводящую к ошибке компиляции:

```c++
template <typename T>
struct Error {
    Error() = delete;
};

int value = 18;
int& ref = value;

Error<decltype(++ref)> e; // compile error shows type of decltype(++ref)
```

В C++14 можно использовать `decltype(auto)` для автоматического вывода типа, 
по правилам `decltype`, а **НЕ** по правилам `auto`

```c++
double x = 1.0;
decltype(x) tmp = x;
decltype(auto) tmp_d = x; // double tmp_d = x;
decltype(auto) tmp_ref = (x); // double& tmp_ref = x;
```

**ВАЖНО**. Если функция возвращает `decltype(auto)`, то `return (result)` со
скобками возвращает ссылку `T&`. Для локальной переменной `result` это висячая
ссылка:

```c++
decltype(auto) Bad() {
    int result = 1;
    return (result);  // int&: dangling reference
}
```

## Variadic Template (C++11) <a id="variadic_templates"></a>

Variadic templates — это одно из самых мощных нововведений C++11, которое позволяет
создавать шаблоны, принимающие произвольное количество аргументов любого типа. 
Это основа для `std::tuple`, `std::function`, идеальной передачи аргументов 
(_perfect forwarding_) и многого другого.

Пакет параметров (parameter pack) обозначается `...`

```c++
template <typename... Args>  // Args is template parameter pack
void func(Args... args);   // args is function parameter pack
```
- `...` означает пакет (pack) - ноль или более аргументов
- `typename...` - принимается произвольное количество типов
- `Args...` - произвольное количество аргументов, но столько же сколько типов

Количество аргументов в пакете можно получить с помощью специальной версии
оператора `sizeof...`:

```c++
template <typename... Args>
void PrintCountArgs(Args... args) {
    std::cout << sizeof...(args) << std::endl;
}  

PrintCountArgs();                 // 0 args
PrintCountArgs(1);                // 1 args
PrintCountArgs(1, 2.5, "hello");  // 3 args with different types
```

Паттерн раскрытия пачки параметров - `args...`

```c++
template <typename... Args>
void func(Args... args);

template <typename... Args>
void call(Args... args) {
    func(args...);    // -> func(x, y);
    func(&args...);   // -> func(&x, &y);
    func(h(args)...); // -> func(h(x), h(y));
    func(const_cast<const Args*>(&args)...); // -> func(const_cast<const int*>(&x), ...)
}

call(1, 1.0); // -> call(int x, double y);
```

Паттерн раскрытия жадно матчит выражение слева:

```c++
// пусть args - x,y,z
func(h(args...) + h(args)...) 
// func(h(x,y,z) + h(x),
//      h(x,y,z) + h(y),
//      h(x,y,z) + h(z))

func(h(args, args...)...)
// func(h(x,x,y,z),
//      h(y,x,y,z),
//      h(z,x,y,z))
```

### Рекурсивный вызов <a id="variadic_templates_recursive"></a>

Рекурсивный подход к распаковке параметров заключается в написании базового
случая для нуля аргументов и случая когда отщипывается один аргумент

```c++
void Print() {
    std::cout << std::endl;
}

template<typename T, typename... Rest>
void Print(const T& first, const Rest&... rest) {
    std::cout << first << " ";
    Print(rest...);
}

int main() {
    Print(1, 2.5, "hello", 'a');  // 1 2.5 hello a
}
```

### Выражения свертки (fold expression, C++17) <a id="fold_expression"></a>

В C++17 введены удобные паттерны свертки использующие `()` и `...`:

- (pack op ...) - (p1 op (p2 op (... (pN-1 op pN)...) - унарная правая свертка
- (... op pack) - (... (p1 op p2) op p3) ... op pN) - унарная левая свертка
- (pack op ... op fini) - (p1 op (p2 op ( ... (pN op fini)...) - бинарная правая
- (init op ... op pack) - ( ... (init op p1) op p2) ... op pN) - бинарная левая

Распечатать все элементы:

```c++
template<typename... Args>
void Print(Args... args) {
    (std::cout << ... << args) << std::endl;
    // ((std::cout << arg1) << arg2) << arg3 ...
}

int main() {
    Print(1, 2.5, "hello");  // 12.5hello
}
```

Добавить пробелы:

```c++
template<typename... Args>
void print(Args... args) {
    ((std::cout << args << " "), ...);  
    // (std::cout << arg1 << " "), (std::cout << arg2 << " "), ...
}
```

### Прозрачная функция <a id="transparent_function"></a>

Можно написать прозрачную оболочку:

```c++
template <typename Func, typename... Args>
decltype(auto) transparent(Func func, Args&&... args) {
    return func(std::forward<Args>(args)...);
}
```

Нужна, например, когда вокруг вызова нужно добавить замер времени или 
логирование (декоратор).

Можно написать ещё более идеальную функцию, которая принимает функциональный
объект

```c++
template <typename Func, typename... Args>
decltype(auto) transparent(Func&& func, Args&&... args) {
    return std::forward<Func>(func)(std::forward<Args>(args)...);
}
```
- Принимает любой вызываемый объект (функцию, лямбду, функтор)
- Принимает любые аргументы для него
- Идеально передаёт их (сохраняет категории значений: lvalue/rvalue)
- Возвращает то, что возвращает вызванная функция с сохранением исходного типа 
  `decltype(auto)`

Чтобы обёртка принимала и указатели на методы класса, вместо прямого вызова
используют `std::invoke` из заголовочного файла `<functional>` (C++17).

```c++
template <typename Func, typename... Args>
decltype(auto) transparent(Func&& func, Args&&... args) {
    return std::invoke(std::forward<Func>(func), std::forward<Args>(args)...);
}
```

## Условный оператор `if constexpr` (C++17) <a id="if_constexpr"></a>

В C++17 появился условный оператор времени компиляции `if constexpr`. Условие должно
быть константным выражением, а ветка, которая **НЕ** выбрана, в шаблоне
**НЕ** инстанцируется.

```c++
template <typename T>
std::string ToString(const T& value) {
    if constexpr (std::is_same_v<T, std::string>) {
        return value;
    } else if constexpr (std::is_arithmetic_v<T>) {
        return std::to_string(value);
    } else {
        return "unknown";
    }
}

ToString(std::string("s"));  // "s"
ToString(5);                 // "5"
ToString(std::pair{1, 2});   // "unknown"
```

- с обычным `if` код **НЕ** скомпилируется, поскольку для `std::string` пришлось бы
  инстанцировать `std::to_string(std::string)`, которого нет
- без `if constexpr` пришлось бы писать перегрузки или специализации

С `if constexpr` рекурсивному variadic-шаблону **НЕ** нужна отдельная функция для
базового случая:

```c++
template <typename T, typename... Rest>
void PrintAll(const T& first, const Rest&... rest) {
    std::cout << first;
    if constexpr (sizeof...(rest) > 0) {
        std::cout << ' ';
        PrintAll(rest...);
    } else {
        std::cout << '\n';
    }
}
 
PrintAll(1, "two", 3.0);  // 1 two 3
```

**ВАЖНО**. Отброшенная ветка все равно проходит первый этап проверки шаблона: ошибка,
**НЕ** зависящая от `T` (например, вызов необъявленной функции без аргументов), будет
и в ней. Вне шаблона `if constexpr` проверяет обе ветки полностью.
