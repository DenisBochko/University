#include <iostream>
#include <limits>
#include <sstream>
#include <string>

int main() {
    std::istringstream input("ABCDEFGHIJ\nXYZ42\n");  // Две строки для проверки.
    char buffer[6] = {};  // Пять символов текста и один завершающий '\0'.
    input.getline(buffer, sizeof buffer);
    std::cout << "Буфер на 5 символов и завершающий ноль: " << buffer << '\n';

    // Буфер заполнился раньше, чем закончилась входная строка, поэтому установлен failbit.
    if (input.fail()) {
        std::cout << "Строка длиннее буфера. Сбрасываем failbit и пропускаем остаток строки.\n";
        input.clear();  // Сбрасываем состояние ошибки, чтобы снова можно было читать.
        // Пропускаем оставшиеся FGHIJ и перевод строки. Большой лимит позволяет дойти до '\n'.
        input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // peek показывает следующий символ без извлечения, поэтому оба вызова дают X.
    std::cout << "peek(): " << static_cast<char>(input.peek()) << '\n';
    std::cout << "Повторный peek(): " << static_cast<char>(input.peek()) << '\n';

    char symbol = '\0';
    input.get(symbol);  // Извлекаем X, следующий символ теперь Y.
    std::cout << "get(): " << symbol << ", следующий: " << static_cast<char>(input.peek()) << '\n';
    input.putback(symbol);  // Возвращаем X в поток.
    std::cout << "После putback(): " << static_cast<char>(input.peek()) << '\n';

    input.ignore(3);  // Пропускаем X, Y, Z. В потоке остаётся 42 и перевод строки.
    std::string rest;
    std::getline(input, rest);
    std::cout << "После ignore(3): " << rest << '\n';
}
