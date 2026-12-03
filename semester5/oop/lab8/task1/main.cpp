#include <iomanip>
#include <iostream>

int main() {
    // поток ввода или вывода хранит свои настройки и состояние
    const int number = 26;
    // oct переключает cout в восьмеричную систему. Обе команды напечатают 32.
    std::cout << "oct: " << std::oct << number << ' ' << number << '\n';
    std::cout << "Следующая команда: " << number << '\n';
    // hex печатает то же число как 1a, а dec возвращает десятичный вывод.
    std::cout << "hex: " << std::hex << number << ' ' << number << '\n';
    std::cout << "Следующая команда: " << number << '\n';
    std::cout << "dec: " << std::dec << number << ' ' << number << '\n';
    std::cout << "Следующая команда: " << number << '\n';

    // setw(6) добавляет четыре дефиса слева от первого 26. Второе 26 идёт без дополнения.
    std::cout << "\nsetfill и setw: " << std::setfill('-')
              << '[' << std::setw(6) << number << "] [" << number << "]\n";
    // Задаём ширину заново. Заполнитель '-' всё ещё хранится в cout.
    std::cout << "Новый setw: [" << std::setw(6) << number << "]\n";
    std::cout << std::setfill(' ');  // Возвращаем пробел для следующих примеров.

    const float value = 12.34567f;
    // defaultfloat выводит четыре значащие цифры с округлением до 12.35.
    std::cout << "\ndefaultfloat: " << std::defaultfloat << std::setprecision(4)
              << value << ' ' << value << '\n';
    std::cout << "Следующая команда: " << value << '\n';
    // Точность осталась 4. Теперь она задаёт число цифр после точки.
    std::cout << "fixed: " << std::fixed << value << '\n';
    std::cout << "scientific: " << std::scientific << value << '\n';

    // Снова задаём setw перед каждым числом. Скобки показывают границы поля.
    std::cout << "\nПоле шириной 12 символов:\n" << std::setprecision(3);
    std::cout << "Обычная запись     [" << std::fixed << std::setw(12) << value << "]\n";
    std::cout << "Научная запись     [" << std::scientific << std::setw(12) << value << "]\n";
    // left ставит число слева и добавляет дефисы справа. right делает наоборот.
    std::cout << "Выравнивание влево [" << std::fixed << std::left << std::setfill('-')
              << std::setw(12) << value << "]\n";
    std::cout << "Выравнивание вправо[" << std::right << std::setw(12) << value << "]\n";
}

// oct, hex и dec меняют основание вывода целых чисел.
// Основание, setfill и setprecision сохраняются до следующего изменения.
// setw задаёт минимальную ширину только для ближайшего поля с числом.
// В defaultfloat setprecision задаёт число значащих цифр,
// а в fixed и scientific — число цифр после точки.
// При выводе число округляется, а значение переменной сохраняется.
// left и right выравнивают число в поле, setfill('-') заполняет свободное место.
