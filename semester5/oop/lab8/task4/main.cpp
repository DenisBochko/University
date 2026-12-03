#include <iostream>
#include <stdexcept>

// Настройки, которые endp(n) и fendp(n, s) передают оператору <<.
struct PageEnd {
    long linesBeforeBreak;  // Сколько строк уже должно быть выведено перед текущей.
    const char* message;    // Строка, которую печатаем при переходе страницы.
};

std::ostream& operator<<(std::ostream& output, const PageEnd& page) {
    if (!output.put('\n')) {  // Завершаем текущую строку. При ошибке счётчик не меняем.
        return output;
    }

    // У каждого потока свой счётчик завершённых строк.
    static const int counterIndex = std::ios_base::xalloc();  // Один раз выделяем индекс.
    long& lines = output.iword(counterIndex);  // Получаем счётчик именно этого потока.
    // В lines пока лежит количество строк до текущей.
    if (lines >= page.linesBeforeBreak) {
        lines = 0;  // Следующая строка начнёт новую страницу.
        output << page.message << '\n';
    } else {
        ++lines;
    }
    return output;  // Возвращаем поток, чтобы цепочку << можно было продолжить.
}

PageEnd fendp(long n, const char* message) {
    if (n <= 0) {
        throw std::invalid_argument("Размер страницы должен быть положительным");
    }
    // До текущей строки уже должно быть выведено n - 1 строк.
    return {n - 1, message};
}

std::ostream& endp(std::ostream& output) {
    // При записи << endp оператор потока вызывает эту функцию. На странице три строки.
    return output << fendp(3, "---------");
}

PageEnd endp(long n) {
    if (n < 0) {
        throw std::invalid_argument("Порог не может быть отрицательным");
    }
    // Текущая строка станет (n + 1)-й, то есть счётчик превысит n.
    return {n, "---------"};
}

int main() {
    std::cout << "endp, переход после 3 строк:\n";
    for (int line = 1; line <= 6; ++line) {
        std::cout << "Строка " << line << endp;
    }

    std::cout << "\nendp(3), переход при превышении 3 строк:\n";
    for (int line = 1; line <= 8; ++line) {
        std::cout << "Строка " << line << endp(3);  // Переход на четвёртой строке.
    }

    std::cout << "\nfendp(2, сообщение), переход после 2 строк:\n";
    for (int line = 1; line <= 4; ++line) {
        // После каждых двух строк печатаем переданное сообщение.
        std::cout << "Строка " << line << fendp(2, "Конец страницы. Продолжение ниже.");
    }
}
