# Лекция 8.2. Полиморфизм

1. [Полиморфизм](#polymorphism)
   - [Виртуальные методы](#virtual_methods)
   - [Спецификатор `override` (C++11)](#virtual_override)
   - [Спецификатор `final` (C++11)](#virtual_final)
   - [Аргументы по умолчанию у виртуальных функций](#virtual_default_args)
   - [Виртуальный деструктор](#virtual_dtor)
   - [Абстрактные классы](#abstract_class)
   - [Срезка и копирование полиморфных объектов](#polymorphic_copy)
   - [Идиома NVI](#nvi)
   - [Приведение полиморфных типов `dynamic_cast`](#dynamic_cast)
   - [RTTI](#rtti)
   - [Расположение полиморфных объектов в памяти](#polymorphism_memory_layout)
   - [Виртуальные вызовы в конструкторе и деструкторе](#virtual_in_ctor)
   - [CRTP](#crtp)

## Полиморфизм <a id="polymorphism"></a>

Полиморфизм - возможность единообразно работать с объектами разных типов
через общий интерфейс. При этом конкретное поведение определяется фактическим 
типом объекта.

Виды полиморфизма:

- статический (на этапе компиляции, шаблоны, перегрузка функций и операторов)
- динамический (во время выполнения программы, виртуальные методы)

```c++
class Shape {
public:
    virtual void Draw() = 0;
    virtual ~Shape() = default;
};
class Circle : public Shape {
public:
    void Draw() override { /* рисуем круг */ }
};
```

### Виртуальные методы <a id="virtual_methods"></a>

Рассмотрим типичную ситуацию, в производном классе переопределен метод
базового класса `Print()`. Объект производного класса приводится к указателю
или ссылке на базовый класс. При вызове метода от ссылки или указателя на 
базовый класс, полученной от объекта производного класса, будет вызываться
метод базового класса.

```c++
struct Base {
    void Print() {
        std::cout << "Base" << std::endl;
    } 
};

struct Derived : Base {
    void Print() {
        std::cout << "Derived" << std::endl;
    } 
};

Derived d;
Base& ref = d;
ref.Print(); // Base
```

**НО** часто хочется, чтобы вызывался метод исходного объекта. Что позволит
хранить указатели или ссылки на объекты разных классов через общего предка 
и вызывать методы классов, которыми изначально являются объекты.

Для этого в C++ есть виртуальные методы, обозначаемые спецификатором `virtual`

```c++
struct Base {
    virtual void Print() {
        std::cout << "Base" << std::endl;
    } 
};

struct Derived : Base {
    void Print() {
        std::cout << "Derived" << std::endl;
    } 
};

Derived d;
Base& ref = d;
ref.Print(); // Derived
```
- ключевое слово `virtual` можно не писать в производном классе для функций
  с той же сигнатурой

Тип является полиморфным, если у него есть хотя бы одна виртуальная функция
или он унаследовал виртуальную функцию.

Для виртуальных функций решение о том, какая вызывается функция при вызове 
через указатель или ссылку, принимается во время выполнения (_runtime_).
Вызов от объекта (`d.Print()`) и квалифицированный вызов (`ref.Base::Print()`)
связываются статически.

### Спецификатор `override` (C++11) <a id="virtual_override"></a>

Когда переопределяется виртуальная функция в наследнике, рекомендуется указывать
спецификатор `override`, который говорит, что функция переопределяет виртуальную
функцию.

Спецификатор `override` позволяет избежать ошибок в написании точной сигнатуры
функции, как в базовом классе.

```c++
struct Base {
    virtual void Print() {
        std::cout << "Base" << std::endl;
    } 
};

struct Derived : Base {
    void Print() override {
        std::cout << "Derived" << std::endl;
    } 
};
```

Если функция помечена `override` и она не полностью совпадает по сигнатуре с 
функцией из базового класса, например, отличается квалификатором `const`,
ref-квалификатором или типами параметров, то будет ошибка компиляции. Что
позволит исправить ошибку на этапе компиляции, а не наблюдать неожиданное
поведение программы и отлавливать ошибку после.

Рекомендуется всегда писать `override` при переопределении функции.

### Спецификатор `final` (C++11) <a id="virtual_final"></a>

Виртуальную функцию можно пометить спецификатором `final`, который запрещает
наследникам переопределять данную функцию.

```c++
struct Base {
    virtual void Print() {
        std::cout << "Base" << std::endl;
    } 
};

struct Derived : Base {
    void Print() final {
        std::cout << "Derived" << std::endl;
    } 
};
```
- при этом при наследовании от `Derived` нельзя переопределить метод `Print()`
  с полностью совпадающей сигнатурой.

Спецификатор `override` можно не писать, так как `final` проверяет, что указан
для виртуальной функции. Рекомендуется у метода указывать что-то одно из `virtual`,
`override`, `final`.

Спецификатор `final` очень полезен, поскольку позволяет компилятору более оптимально
оптимизировать код, выполняю девиртуализацию вызовов.

### Аргументы по умолчанию у виртуальных функций <a id="virtual_default_args"></a>

Аргументы по умолчанию подставляются **на этапе компиляции** по **статическому**
типу выражения, а сама функция выбирается **во время выполнения** по
**динамическому** типу. Если базовый класс и наследник задают разные значения
по умолчанию, получается смесь: тело функции из наследника, аргумент из базового
класса.

```c++
struct Base {
    virtual void Print(int x = 1) const { std::cout << "Base " << x << std::endl; }
    virtual ~Base() = default;
};

struct Derived : Base {
    void Print(int x = 2) const override { std::cout << "Derived " << x << std::endl; }
};

Derived d;
const Base& ref = d;
ref.Print(); // Derived 1
d.Print();   // Derived 2
```

Лучше **НЕ** переопределять аргументы по умолчанию в наследниках, а ещё лучше
вообще **НЕ** использовать их в виртуальных функциях. Если значение по умолчанию
нужно, его задают в невиртуальной открытой функции ([идиома NVI](#nvi)).

### Виртуальный деструктор <a id="virtual_dtor"></a>

Когда есть класс с виртуальными методами, то необходимо помечать деструктор
виртуальным. Иначе удаление объекта наследника через указатель на базовый
класс без виртуального деструктора — **UB**. На практике **НЕ** вызывается 
деструктор наследника и возникает утечка ресурса.

```c++
struct Base {
    virtual void Print() {
        std::cout << "Base" << std::endl;
    }
    virtual ~Base() = default;
};
```

### Абстрактные классы <a id="abstract_class"></a>

В C++ есть возможность создать виртуальную функцию, которая **НЕ** определена
в базовом классе и **обязательна** к переопределению в производных классах.
Такая функция называется чисто виртуальной функцией (pure virtual function).

Синтаксис: `virtual void func_name() = 0;`

Абстрактный класс - класс, который имеет хотя бы одну чисто виртуальную функцию.
Создание экземпляра абстрактного класса невозможно. Абстрактный класс служит
для создания интерфейсов.

```c++
struct Shape {
    virtual double Area() const = 0;
    virtual ~Shape() = default;
};
```
- деструктор тоже лучше сразу объявить виртуальным

Если наследник **НЕ** переопределит чисто виртуальный метод, он тоже станет
абстрактным. Ошибка компиляции возникнет при попытке создать такой объект.

```c++
struct Rectangle : Shape {
    Rectangle(double x, double y) : x(x), y(y) {}
    double x = 0;
    double y = 0;
    double Area() const override {
        return x * y;
    }
};

struct Circle : Shape {
    explicit Circle(double r) : r(r) {}
    double r = 0;
    double Area() const override {
        return std::numbers::pi * r * r;
    }
};
```
- поскольку базовый класс виртуальный, то наследники не могут быть агрегатами, 
  конструктор для них обязателен в таком случае
- `std::numbers::pi` из заголовочного файла `<numbers>` (C++20)

Можно хранить указатели на базовый класс и получить полиморфное поведение:

```c++
std::vector<std::unique_ptr<Shape>> shapes;
shapes.push_back(std::make_unique<Circle>(1));
shapes.push_back(std::make_unique<Rectangle>(1, 2));

for (const auto& shape : shapes) {
    std::cout << shape->Area() << std::endl;
}
```

Чисто виртуальную функцию можно определить вне класса для абстрактного класса,
**НО** такой класс всё равно нельзя создавать:

```c++
double Shape::Area() const { return 0.0; }
```
- вызвать её можно явно, с квалификацией `Shape::Area()` из наследника

Иногда нужно сделать класс абстрактным, но в нём нет функции, которую логично
сделать чисто виртуальной. Тогда чисто виртуальным объявляют **деструктор**.
У такого деструктора определение **обязательно**, поскольку деструктор
наследника всегда вызывает деструктор базы, иначе будет ошибка линковки
(`undefined reference to Interface::~Interface()`):

```c++
struct Interface {
    virtual ~Interface() = 0;
};
Interface::~Interface() = default; // required

struct Impl : Interface {};        // OK
```

### Срезка и копирование полиморфных объектов <a id="polymorphic_copy"></a>

Полиморфизм работает **только** через указатели и ссылки. При копировании
наследника в объект базового класса происходит срезка (_slicing_): копируется
только базовая часть, и переопределения теряются, поскольку у копии `vptr`
указывает на таблицу базового класса.

```c++
struct Base {
    virtual void Print() const { std::cout << "Base" << std::endl; }
    virtual ~Base() = default;
};

struct Derived : Base {
    void Print() const override { std::cout << "Derived" << std::endl; }
};

void PrintByValue(Base obj) { obj.Print(); }
void PrintByRef(const Base& obj) { obj.Print(); }

Derived d;
Base copy = d;
copy.Print();    // Base
PrintByValue(d); // Base
PrintByRef(d);   // Derived
```

Чтобы такая ошибка **НЕ** компилировалась, у полиморфного базового класса
копирование делают `protected`. Наследники при этом копируются как обычно,
а срезка становится ошибкой компиляции:

```c++
struct Shape {
    Shape() = default;
    virtual ~Shape() = default;
    virtual double Area() const = 0;
protected:
    Shape(const Shape&) = default;
    Shape& operator=(const Shape&) = default;
};
```
- `Base copy = d;` для такого класса — ошибка компиляции

Теперь нельзя скопировать объект, имея только указатель на базовый класс, например,
`std::vector<std::unique_ptr<Shape>>`. Конструктор **НЕ** может быть виртуальным,
поскольку при создании тип объекта должен быть известен. Поэтому добавляют 
виртуальный метод `Clone()`, где каждый наследник создаёт копию себя:

```c++
struct Shape {
    // ... as above
    virtual std::unique_ptr<Shape> Clone() const = 0;
};

struct Circle : Shape {
    // ...
    std::unique_ptr<Shape> Clone() const override {
        return std::make_unique<Circle>(*this);
    }
};

struct Rectangle : Shape {
    // ...
    std::unique_ptr<Shape> Clone() const override {
        return std::make_unique<Rectangle>(*this);
    }
};

std::vector<std::unique_ptr<Shape>> shapes;
shapes.push_back(std::make_unique<Circle>(1));
shapes.push_back(std::make_unique<Rectangle>(1, 2));

std::vector<std::unique_ptr<Shape>> copies;
for (const auto& shape : shapes) {
    copies.push_back(shape->Clone());
}
std::cout << copies[1]->Area() << std::endl; // 2
```
- внутри класса наследника вызов защищённого конструктора копирования
  базового класса разрешён

Возвращаемый тип переопределения может отличаться от базового, если это
указатель или ссылка на наследника — **ковариантный возвращаемый тип**:

```c++
struct Base {
    virtual Base* Clone() const { return new Base(*this); }
    virtual ~Base() = default;
};

struct Derived : Base {
    Derived* Clone() const override { return new Derived(*this); } // covariant
};
```
- ковариантность работает **только** для сырых указателей и ссылок. Для
  `std::unique_ptr<Derived>` и `std::unique_ptr<Base>` она **НЕ** работает,
  поскольку это несвязанные типы

Обойти это ограничение можно используя идиому NVI, определив **НЕ** виртуальный
метод `Clone()`, который как раз оборачивает вызов в умный указатель 
возвращаемое значение уже виртуального приватного метода `CloneImpl()`

### Идиома NVI <a id="nvi"></a>

NVI (_Non-Virtual Interface_) - идиома, при которой открытые методы класса
**НЕ** виртуальные, а виртуальные методы закрытые. Открытый метод задаёт
неизменную последовательность действий (проверки, логирование, блокировки),
а наследники переопределяют только изменяемые шаги.

Закрытую виртуальную функцию **можно** переопределить в наследнике: `private`
запрещает её **вызов** из наследника, но **НЕ** переопределение.

```c++
class Logger {
public:
    void Log(const std::string& message) {
        std::cout << "[" << Level() << "] ";
        Write(message);
        std::cout << std::endl;
    }
    virtual ~Logger() = default;
private:
    virtual const char* Level() const { return "INFO"; }
    virtual void Write(const std::string& message) = 0;
};

class ConsoleLogger : public Logger {
private:
    void Write(const std::string& message) override { std::cout << message; }
};

class ErrorLogger : public Logger {
private:
    const char* Level() const override { return "ERROR"; }
    void Write(const std::string& message) override { std::cout << message << "!"; }
};

ConsoleLogger console;
ErrorLogger error;
console.Log("started"); // [INFO] started
error.Log("failed");    // [ERROR] failed!
```
- формат вывода `[уровень] сообщение` гарантирует базовый класс, и наследник
  **НЕ** может его нарушить
- аргументы по умолчанию удобно задавать в открытом невиртуальном методе

### Приведение полиморфных типов `dynamic_cast` <a id="dynamic_cast"></a>

Если тип является полиморфным, то можно привести один тип к другому
во время выполнения программы (_runtime_). Для этого существует `dynamic_cast`.

Приведение типов с помощью `dynamic_cast` позволяет безопасно привести
полиморфный тип по иерархии наследования от базового к наследнику, если
за ссылкой или указателем на базовый класс действительно хранится 
производный класс.

Для приведения вниз (_downcast_) и вбок (_cross-cast_) исходный тип должен
быть полиморфным. Приведение вверх (_upcast_) работает и для неполиморфных 
типов, но это обычное статическое преобразование.

```c++
struct Base {
    virtual void Func() const {}
    virtual ~Base() = default;
};

struct Derived : Base {
    void Func() const override {}
};

Derived d;
Base& b = d;
Derived& ref_d = dynamic_cast<Derived&>(b);
ref_d.Func();
```

В случае, если приведение осуществляется к ссылке и объект **НЕ** является `Derived`, 
будет выброшено исключение `std::bad_cast`.

В случае, если приведение осуществляется к указателю и тип **НЕ** является `Derived`, 
то будет возвращен `nullptr`.

```c++
Derived d;
Base& b = d;
Derived* ptr_d = dynamic_cast<Derived*>(&b);
if (ptr_d) {
    ptr_d->Func();
}
Base base; 
Derived* p = dynamic_cast<Derived*>(&base); // nullptr
```

Поскольку приведение типов работает в _runtime_, то это более дорогая операция
с точки зрения производительности, чем другие виды приведения `static_cast`, 
`reinterpret_cast`.

Приведение типов `dynamic_cast` возможно во время выполнения, поскольку в 
статической памяти хранится дополнительная информация о реальном типе объекта. 

Особенности `dynamic_cast`:

- Использует механизм RTTI (Run-Time Type Information).
- Для downcast и cross-cast исходный тип должен быть полиморфным

При множественном наследовании `dynamic_cast` от ссылки на базовый класс, 
полученной для производного класса, может выполнить приведение ко второму
базовому классу, поскольку знает, что исходный тип - это производный класс
с двумя базовыми классами. Для приведения вбок (`B1&` → `B2&`) `static_cast`
выдаст ошибку компиляции, а `reinterpret_cast` скомпилируется, но **НЕ** 
сдвинет адрес, и обращение через результат будет **UB**. Для приведения вниз
`static_cast` компилируется, но не проверяет тип, и, если объект на самом деле
**НЕ** `Derived`, будет **UB**.

Особый случай - приведение к `void*`. Инструкция `dynamic_cast<void*>(p)`
возвращает адрес самого производного (_most derived_) объекта.

### RTTI <a id="rtti"></a>

RTTI включает три основных инструмента:

- Оператор `typeid`
- Класс `std::type_info`
- Оператор приведения типа `dynamic_cast`

В C++ есть встроенный оператор `typeid`, который позволяет получить информацию
о типе. Его можно применять как к выражению, так и к типу.

Оператор `typeid` возвращает объект типа `std::type_info`, у которого есть
метод `name()`, возвращающий манглированное имя.

```c++
Derived d;
Base& b = d;
std::cout << typeid(b).name() << std::endl; // 7Derived
```
- `typeid` от выражения полиморфного типа даёт **динамический** тип,
  от неполиморфного — статический
- `name()` возвращает **implementation-defined** строку (GCC/Clang выдают
  манглированное имя, MSVC — читаемое `struct Derived`)

Чтобы узнать тип без манглирования, можно воспользоваться утилитой `c++filt`

```sh
c++filt -t 7Derived
```

Если класс поместить в пространство имён, то его манглированное имя будет
также включать эту информацию.

Особенности использования RTTI:

- для `typeid`, `std::type_info`, `std::bad_cast` нужно подключить `<typeinfo>`
- `typeid(*p)` для нулевого указателя `p` на полиморфный тип выбрасывает
  исключение `std::bad_typeid`
- объекты `std::type_info` можно сравнивать: `typeid(*p) == typeid(Derived)`
  проверяет **точный** тип, в отличие от `dynamic_cast`, который успешен и для
  наследников `Derived`
- RTTI можно отключить флагом компилятора `-fno-rtti` (так делают во встраиваемых
  системах и некоторых крупных проектах ради размера бинарника), тогда
  `dynamic_cast` для полиморфных типов и `typeid` работать **НЕ** будут
- использовать `dynamic_cast` и `typeid`, чтобы выбрать действие по типу
  (`if (dynamic_cast<Circle*>(p)) ... else if ...`) **НЕ** следует, это
  признак плохого дизайна и такое поведение стоит выносить в виртуальную функцию

### Расположение полиморфных объектов в памяти <a id="polymorphism_memory_layout"></a>

Когда в классе появляется виртуальная функция, то в статической памяти
появляется таблица виртуальных функций для данного типа. В таблице хранятся 
смещение до начала объекта (offset-to-top), указатель на `std::type_info`
и указатели на **все** виртуальные функции.

В самом объекте хранится так называемый `vptr`, указатель на первую виртуальную 
функцию в таблице, расположенную в статической памяти.

### Виртуальные вызовы в конструкторе и деструкторе <a id="virtual_in_ctor"></a>

Когда конструируется базовый класс, часть наследника ещё **НЕ** создана, то есть
его поля **НЕ** инициализированы. Поэтому вызов виртуальной функции из конструктора
базового класса вызывает версию **базового** класса, а **НЕ** наследника. Объект
на этом этапе считается объектом базового класса. Технически конструктор базового
класса записывает в `vptr` адрес таблицы базового класса, а конструктор наследника
потом перезаписывает его своей таблицей.

С деструктором аналогично, но в обратном порядке: к моменту вызова деструктора
базового класса часть наследника уже разрушена.

```c++
struct Base {
    Base() { Hello(); }
    virtual ~Base() { Hello(); }
    virtual void Hello() const { std::cout << "Base::Hello" << std::endl; }
};

struct Derived : Base {
    std::string name = "Derived";
    void Hello() const override { std::cout << name << "::Hello" << std::endl; }
};

{
    Derived d; // Base::Hello
    d.Hello(); // Derived::Hello
}              // Base::Hello
```
- если бы вызывалась версия наследника, она обратилась бы к ещё **НЕ** созданному
  полю `name`
- вызов **чисто** виртуальной функции из конструктора или деструктора
  абстрактного класса - **UB** (обычно падение с `pure virtual method called`)

Следует взять за правило - **НЕ** вызывать виртуальные функции в конструкторах 
и деструкторах. Если после создания объекта нужна полиморфная инициализация,
используют отдельный метод или фабричную функцию.

### CRTP <a id="crtp"></a>

CRTP (Curiously Recurring Template Pattern) - идиома C++, которая позволяет
использовать статический полиморфизм на шаблонах вместо динамического.

```c++
template <typename Derived>
struct Base {
    void Func() {
        static_cast<Derived*>(this)->FuncImpl();
    }
};

struct Impl : Base<Impl> {
    void FuncImpl() { /* some code */ }
};
```
- в константных методах приводится к `const Derived*`

Методы базового класса и наследника называют специально по-разному (`Func` и
`FuncImpl`). Иначе, если базовый класс вызывает у наследника метод с **тем же**
именем, а наследник его **НЕ** определил, то будет выбран метод базового класса, 
поскольку в наследнике он присутствует, что в свою очередь приведет к бесконечной
рекурсии:

```c++
template <typename Derived>
struct Base {
    void Func() { static_cast<Derived*>(this)->Func(); } // Impl has no Func
};
struct Impl : Base<Impl> {};

Impl i;
i.Func(); // infinite recursion
```
- GCC и Clang предупреждают об этом с `-Wall` (`-Winfinite-recursion`)

При использовании CRTP получают вызов функции наследника при вызове от базового
класса без виртуальных функций, поскольку тип наследника (параметр шаблона) 
известен на этапе компиляции.

Особенности CRTP:

- нет таблицы виртуальных функций и `vptr`
- нет косвенного вызова через таблицу, а компилятор может встроить вызов 
  `FuncImpl()`
- при отсутствии метода у наследника будет ошибка компиляции
- нельзя сложить в контейнер разные типы, `Shape<Circle>`, `Shape<Rectangle>`

CRTP подходит, когда набор типов известен на этапе компиляции. Если тип объекта
становится известен только во время работы программы нужны виртуальные функции.

Типичных применения CRTP два:

1. Статический интерфейс.
2. Миксины (_mixin_ - примесь)

В первом случае, нельзя использовать разные типы в контейнере, но можно вызывать
метод классов наследников через базовый метод, во внешней шаблонной функции. 
Можно использовать когда все типы известны на этапе компиляции и необходимо
иметь общий интерфейс без накладных расходов на виртуальные функции.

```c++
template <typename Derived>
struct Shape {
    void Draw() const {
        return static_cast<const Derived*>(this)->AreaImpl();
    }
    double Area() const {
        return static_cast<const Derived*>(this)->AreaImpl();
    }
};
struct Circle : public Shape<Circle> {
    double r;
    explicit Circle(double r) : r(r) {}
    void DrawImpl(std::ostream& os) const { os << "Circle"; }
    double AreaImpl() const { return std::numbers::pi * r * r; }
};
struct Square : public Shape<Square> {
    explicit Square(double side) : side(side) {}
    double side = 0;
    void DrawImpl(std::ostream& os) const { os << "Square"; }
    double AreaImpl() const { return side * side; }
};

template <typename T>
void Render(const Shape<T>& shape) {
    shape.Draw(std::cout);
    std::cout << ": area = " << shape.area() << '\n';
}
```
- общий интерфейс для всех без накладных расходов виртуальных функций
- явный контракт на наличие методов в наследниках и ошибка компиляции в случае
  отсутствия реализаций
- базовый класс может содержать общие методы, например, метод, возвращающий
  соотношение площади и периметра

Во втором случае базовый класс добавляет наследнику готовую функциональность

```c++
template <typename Derived>
struct Instance {
    static inline std::size_t count = 0;
    Instance() { ++count; }
    Instance(const Instance&) { ++count; }
    ~Instance() { --count; }
};

struct Widget : Instance<Widget> {};
struct Button : Instance<Button> {};

Widget w1, w2;
Button b1;
{
    Widget w3;
    std::cout << Instance<Widget>::count << ' '
        << Instance<Button>::count << std::endl; // 3 1
}
std::cout << Instance<Widget>::count << std::endl; // 2
```
- поскольку `Instance<Widget>` и `Instance<Button>` разные классы, то и счетчики
  разные

В стандартной библиотеке CRTP представлен `std::enable_shared_from_this<T>`.
Класс унаследованный от `std::enable_shared_from_this<Class>` получает метод
`shared_from_this()`, использование которого позволяет избежать проблемы двойного
удаления при некоторых сценариях использования `std::shared_ptr`.

```c++
class Session {
public:
    std::shared_ptr<Session> Self() { return std::shared_ptr<Session>(this); }
};

auto s = std::make_shared<Session>();
auto other = s->Self();   // create new control block for existing ptr
```
- иногда внутри класса бывает потребность отдать умный указатель на себя, это
  обычно происходит **НЕ** аналогичным образом, а например при передаче себя в
  обработчик асинхронной функции
- использовать `this` нельзя, потому что внутри `Self()` будет создан для того 
  же указателя новый умный указатель и контрольный блок, что приведет к двойному
  удалению одних и тех же данных

Класс `std::enable_shared_from_this<T>` используется следующим образом:

```c++
class Session : public std::enable_shared_from_this<Session> {
    std::shared_ptr<Session> Self() { return shared_from_this(); }
};
```
- наследование должно быть публичным
- класс должен конструироваться только `shared_ptr` и не может быть на стеке
  или сконструирован из `unique_ptr`
- нельзя вызывать `shared_from_this()` в конструкторе

Внутри базового класса хранится `weak_ptr<T>`. Когда объект впервые попадает под
управление `shared_ptr` (через `make_shared` или `shared_ptr<T>(new T)`),
конструктор `shared_ptr` записывает в `weak_ptr` ссылку на свой блок управления.
Это возможно благодаря тому, что в `shared_ptr` есть метод, имеющий перегрузку,
для случая, когда среди наследников класса есть `std::enable_shared_from_this<T>`.
Вызов этого метода после конструирования объекта и позволяет при наличии такого
наследника записать в `weak_ptr<T>` базового класса указатель на контрольный блок.
Метод `shared_from_this()` просто делает `weak_ptr.lock()`, поэтому новый указатель
разделяет уже существующий счётчик.
