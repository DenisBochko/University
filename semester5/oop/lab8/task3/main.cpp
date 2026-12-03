#include <iostream>
#include <sstream>

int main() {
    using std::ios;
    const ios::fmtflags oldFlags = std::cout.flags();  // Сохраняем исходные флаги вывода.
    const int number = 42;

    std::cout.setf(ios::hex, ios::basefield);  // Меняем настройку в группе оснований.
    std::cout.setf(ios::showbase | ios::uppercase);  // Включаем префикс 0X и заглавные буквы.
    std::cout << "hex + showbase + uppercase: " << number << '\n';

    std::cout.setf(ios::oct, ios::basefield);  // Основание меняется, showbase сохраняется.
    std::cout << "oct + showbase: " << number << '\n';
    std::cout.unsetf(ios::showbase | ios::uppercase);  // Снимаем оба флага.
    std::cout << "oct после unsetf(showbase): " << number << '\n';

    std::cout.setf(ios::dec, ios::basefield);
    std::cout.setf(ios::showpos);  // Печатаем знак плюса у положительного числа.
    std::cout << "dec + showpos: " << number << '\n';
    std::cout.unsetf(ios::showpos);
    std::cout.setf(ios::boolalpha);  // Печатаем true и false словами.
    std::cout << "boolalpha: " << true << ' ' << false << '\n';
    std::cout.flags(oldFlags);  // Возвращаем исходные настройки cout.

    // Поток ввода хранит свои флаги. Меняем основание перед чтением каждого числа.
    std::istringstream input("2a 52 42 true");
    int hexadecimal = 0, octal = 0, decimal = 0;
    bool logical = false;

    input.setf(ios::hex, ios::basefield);
    input >> hexadecimal;  // 2a в шестнадцатеричной системе даёт 42.
    input.setf(ios::oct, ios::basefield);
    input >> octal;  // 52 в восьмеричной системе тоже даёт 42.
    input.setf(ios::dec, ios::basefield);
    input >> decimal;
    input.setf(ios::boolalpha);  // Теперь >> умеет прочитать слово true в bool.
    input >> logical;
    if (!input) {  // Проверяем, удалось ли прочитать все четыре значения.
        std::cerr << "Ошибка ввода\n";
        return 1;
    }

    std::cout << "Ввод 2a, 52 и 42 в разных системах: "
              << hexadecimal << ", " << octal << ", " << decimal << '\n';
    std::cout << "Ввод true с boolalpha: " << logical << '\n';
}
