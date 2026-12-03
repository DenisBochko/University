#include <iostream>
#include <sstream>
#include <string>

int main() {
    // Методы с аргументом задают новые настройки и возвращают прежние значения.
    const char oldFill = std::cout.fill('.');
    const std::streamsize oldPrecision = std::cout.precision(4);
    // Вызов без аргумента показывает текущую настройку.
    std::cout << "Заполнитель = '" << std::cout.fill()
              << "', точность = " << std::cout.precision() << '\n';

    const double value = 12.34567;
    std::cout << "Вывод: [";
    // Задаём ширину после открывающей скобки, чтобы поле применилось к числу.
    std::cout.width(10);
    std::cout << value << "] [" << value << "]\n";
    std::cout << "Ширина после вывода: " << std::cout.width() << '\n';

    // Восстанавливаем настройки вывода, сохранённые в начале.
    std::cout.fill(oldFill);
    std::cout.precision(oldPrecision);

    std::istringstream input("abcdef");  // Читаем из строки в памяти.
    std::string first, second;
    input.width(3);  // Для ввода строки это предельное число символов.
    input >> first >> second;  // Первое чтение берёт abc и сбрасывает ширину. Второе берёт def.
    std::cout << "Ввод с width(3): [" << first << "] [" << second << "]\n";
    std::cout << "Ширина после ввода: " << input.width() << '\n';
}

// width(), fill() и precision() управляют шириной поля,
// символом заполнения и точностью вывода.
// Вызов с аргументом задаёт настройку, без аргумента читает её.
// fill и precision сохраняются, а width сбрасывается после вывода числа
// или чтения строки через >>.
// При вводе width(3) ограничивает чтение тремя символами:
// из "abcdef" первое чтение берёт "abc", второе — "def".
