#include <iostream>
#include <vector>
#include <fstream>
#include <gmp.h>

using namespace std;

class Fraction
{
private:

    mpz_t numerator;
    mpz_t denominator;

public:
    
    // Конструктор по умолчанию
    Fraction()
    {
        // mpz_init(x): инициализируем большое целое x
        mpz_init(numerator);
        mpz_init(denominator);
    }

    // Конструктор с параметрами
    Fraction(const char* num, const char* den)
    {
        // mpz_init(x): инициализируем большое целое x
        mpz_init(numerator);
        mpz_init(denominator);

        Set(num, den);
    }

    // Установка значений числителю и знаменателю
    void Set(const char* num, const char* den)
    {
        // mpz_set_str(a, a_, base): числу a присваиваем значение a_ в системе счисления base,        
        // вернёт 0, если данные успешно считались (данные: "целое число")
        if (!num || !den || num[0] == '\0' || den[0] == '\0' || // Проверка на пустые строки
            mpz_set_str(numerator, num, 10) != 0 || mpz_set_str(denominator, den, 10) != 0) // Проверка на некорректные данные
        {
            // mpz_clear(x): освобождает память, выделенную под x
            mpz_clear(numerator);
            mpz_clear(denominator);
            throw invalid_argument("Некорректный ввод данных.");
        }

        // mpz_cmp_ui(a1, a2): сравнение a1 с a2. Если равны, вернёт 0
        if (mpz_cmp_ui(denominator, 0) == 0)
        {
            mpz_clear(numerator);
            mpz_clear(denominator);
            throw invalid_argument("Знаменатель не может быть равен 0.");
        }

        // Перенесём минус из знаменателя в числитель. Или сократим минусы
        if (mpz_sgn(denominator) < 0) // Если знаменатель отрицательный, то 
        {
            // mpz_neg(a, b): a = -b
            mpz_neg(numerator, numerator);      // Меняем знак числителя на противоположный
            mpz_neg(denominator, denominator);  // Меняем знак знаменателя на противоположный
        }
    }

    // Сокращение дроби
    void reduce()
    {
        mpz_t gcd;
        mpz_init(gcd);

        // mpz_gcd(a, b, c): a = НОД(b, c)
        mpz_gcd(gcd, numerator, denominator);

        // mpz_divexact(a, b, c): a = b / c
        // использовать можно, когда деление выполняется без остатка
        mpz_divexact(numerator, numerator, gcd);
        mpz_divexact(denominator, denominator, gcd);

        mpz_clear(gcd);
    }

    // Формирование десятичной дроби
    string toDecimal(size_t digitNumber = 15) const
    {
        // Если числитель равен 0, то дробь равна 0
        // mpz_cmp_ui(a, b): сравнивает большое число a с обычным числом b
        if (mpz_cmp_ui(numerator, 0) == 0)
            return "0";

        mpz_t numAbs;       // Модуль числителя
        mpz_t denAbs;       // Модуль знаменателя
        mpz_t integerPart;  // Целая часть дроби
        mpz_t remainder;    // Остаток от деления
        mpz_t temp;         // Временная переменная: remainder * 10
        mpz_t digit;        // Очередная цифра после запятой

        // mpz_init(x): инициализируем большое целое x
        mpz_init(numAbs);
        mpz_init(denAbs);
        mpz_init(integerPart);
        mpz_init(remainder);
        mpz_init(temp);
        mpz_init(digit);

        string result;      // сюда будем собирать весь ответ
        string fractional;  // сюда будем собирать цифры после запятой

        // mpz_abs(a, b): a = |b|
        mpz_abs(numAbs, numerator);
        mpz_abs(denAbs, denominator);

        // mpz_tdiv_qr(a, b, c, d): a = c / d, b = c % d
        mpz_tdiv_qr(integerPart, remainder, numAbs, denAbs);

        // Если дробь отрицательная, добавляем знак "-"
        // mpz_sgn(a): определяет знак числа a
        if (mpz_sgn(numerator) < 0)
            result += "-";

        // Переводим целую часть в строку
        // mpz_sizeinbase(a, 10): количество цифр числа a в десятичной системе
        size_t len = mpz_sizeinbase(integerPart, 10) + 2;
        char* buffer = new char[len];

        // mpz_get_str(a, 10, b): переводит число b в десятичную строку a
        mpz_get_str(buffer, 10, integerPart);
        result += buffer;

        delete[] buffer;

        if (mpz_cmp_ui(remainder, 0) == 0 // Если остаток равен 0, значит дробь конечная
            || digitNumber == 0) // Или числа за запятой не нужно выводить 
        {
            mpz_clear(numAbs); mpz_clear(denAbs);
            mpz_clear(integerPart); mpz_clear(remainder);
            mpz_clear(temp); mpz_clear(digit);
            return result;
        }

        // Добавляем десятичную точку
        result += ".";

        // Делаем деление в столбик, но не больше digitNumber знаков
        while (mpz_cmp_ui(remainder, 0) != 0 && fractional.size() < digitNumber)
        {
            // mpz_mul_ui(a, b, c): a = b * c
            mpz_mul_ui(temp, remainder, 10);

            // mpz_tdiv_qr(a, b, c, d): a = c / d, b = c % d
            mpz_tdiv_qr(digit, remainder, temp, denAbs);

            // mpz_get_ui(a): возвращает значение большого числа a как unsigned long
            fractional += char('0' + mpz_get_ui(digit));
        }

        result += fractional;

        mpz_clear(numAbs); mpz_clear(denAbs);
        mpz_clear(integerPart); mpz_clear(remainder);
        mpz_clear(temp); mpz_clear(digit);

        return result;
    } 

    // Метод вывода на экран и в файл 
    void print(ostream& file) const
    {
        size_t len1 = mpz_sizeinbase(numerator, 10) + 2;
        size_t len2 = mpz_sizeinbase(denominator, 10) + 2;

        char* numStr = new char[len1];
        char* denStr = new char[len2];

        // mpz_get_str(a, 10, b): переводит большое число b в десятичную строку a
        mpz_get_str(numStr, 10, numerator);
        mpz_get_str(denStr, 10, denominator);

        cout << numStr << "/" << denStr;
        file << numStr << "/" << denStr;

        delete[] numStr;
        delete[] denStr;
    }

    // Оператор присваивания
    Fraction& operator=(const Fraction& other)
    {
        if (this != &other)
        {
            // mpz_set(a, b): a = b
            mpz_set(numerator, other.numerator);
            mpz_set(denominator, other.denominator);
        }

        return *this;
    }

    // Перегрузка + : a/b + c/d = (ad + bc) / (bd)
    Fraction operator+(const Fraction& other) const
    {
        Fraction result("0", "1");

        mpz_t temp;
        mpz_init(temp);

        // mpz_mul(a, b, c): a = b * c
        mpz_mul(result.numerator, numerator, other.denominator);
        
        mpz_mul(temp, other.numerator, denominator);

        // mpz_add(a, b, c): a = b + c
        mpz_add(result.numerator, result.numerator, temp);

        mpz_mul(result.denominator, denominator, other.denominator);

        mpz_clear(temp);

        result.reduce();
        return result;
    }

    // Перегрузка - : a/b - c/d = (ad - bc) / (bd)
    Fraction operator-(const Fraction& other) const
    {
        Fraction result("0", "1");

        mpz_t temp;
        mpz_init(temp);

        // mpz_mul(a, b, c): a = b * c
        mpz_mul(result.numerator, numerator, other.denominator);

        mpz_mul(temp, other.numerator, denominator);

        // mpz_sub(a, b, c): a = b - c
        mpz_sub(result.numerator, result.numerator, temp);

        mpz_mul(result.denominator, denominator, other.denominator);

        mpz_clear(temp);

        result.reduce();
        return result;
    }

    // Перегрузка * : a/b * c/d = (ac) / (bd)
    Fraction operator*(const Fraction& other) const
    {
        Fraction result("0", "1");

        // mpz_mul(a, b, c): a = b * c
        mpz_mul(result.numerator, numerator, other.numerator);
        mpz_mul(result.denominator, denominator, other.denominator);

        result.reduce();
        return result;
    }

    // Перегрузка / : (a/b) / (c/d) = (a/b) * (d/c)
    Fraction operator/(const Fraction& other) const
    {
        // Если чисдитель дроби справа = 0, то грустим
        if (mpz_cmp_ui(other.numerator, 0) == 0)
            throw invalid_argument("Деление на ноль невозможно.");

        Fraction result("0", "1");

        // mpz_mul(a, b, c): a = b * c
        mpz_mul(result.numerator, numerator, other.denominator);
        mpz_mul(result.denominator, denominator, other.numerator);

        // Если после деления знаменатель стал отрицательным, переносим минус в числитель
        // mpz_sgn(a): определяет знак числа a
        if (mpz_sgn(result.denominator) < 0)
        {
            // mpz_neg(a, b): a = -b
            mpz_neg(result.numerator, result.numerator);
            mpz_neg(result.denominator, result.denominator);
        }

        result.reduce();
        return result;
    }

    ~Fraction()
    {
        mpz_clear(numerator);
        mpz_clear(denominator);
    }

};

int main()
{    
    // Поймаем ошибки
    // Fraction error("", "");
    // Fraction error("1", "0");

    // Создаём объекты класса и записываем в них данные
    Fraction f1("123458", "784");
    Fraction f2;
    f2.Set("123321", "291147");

    // Значения арифмитических операций
    Fraction sum;   sum = f1 + f1;
    Fraction diff;  diff = f1 - f2;
    Fraction prod;  prod = f1 * f2;
    Fraction quot;  quot = f1 / f2;

    // Создайм файл, в который будем одновременного с выводом на экран записывать данные
    ofstream file("fout.txt");

    // Создаём лямбда-функцию для одновременного вывода на экран и в файл
    // Именно лямбда, чтобы каждый раз не передавать параметр file
    // auto - тип будет выведен автоматически
    // printText - имя лямбда-функции
    // [&] - учитывай все ранее объявленные переменные
    // (string text) - параметр, который будем выводить
    auto printText = [&](string text)
    {
        cout << text;
        file << text;
    };

// Вывод дроби f1
    printText("fract1 = "); f1.print(file); printText(" = "); printText(f1.toDecimal());
    printText(" = <Установим 3 знака после запятой> = ");  printText(f1.toDecimal(3) + "\n");

// Вывод дроби f2
    printText("fract2 = "); f2.print(file); printText(" = ");

    f2.reduce(); // сократим f2

    f2.print(file); printText(" = "); printText(f2.toDecimal() + "\n"); 

    printText("\n"); // Переходим к арифмитичесикм операциям

// Cумма
    printText("sum  = fract1 + fract2 = "); f1.print(file); printText(" + "); f2.print(file); 
    printText(" = "); sum.print(file); printText(" = "); printText(diff.toDecimal() + "\n");

// Разность
    printText("diff = fract1 - fract2 = "); f1.print(file); printText(" - "); f2.print(file); 
    printText(" = "); diff.print(file); printText(" = "); printText(diff.toDecimal() + "\n");

// Произведение
    printText("prod = fract1 * fract2 = "); f1.print(file); printText(" * "); f2.print(file); 
    printText(" = "); prod.print(file); printText(" = "); printText(prod.toDecimal() + "\n");

// Отношение
    printText("quot = fract1 / fract2 = "); f1.print(file); printText(" / "); f2.print(file); 
    printText(" = "); quot.print(file); printText(" = "); printText(quot.toDecimal() + "\n");

    printText("\n");
    return 0;
}
