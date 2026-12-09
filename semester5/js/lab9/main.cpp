#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

constexpr int port = 8000;
constexpr std::size_t maxHeaders = 16 * 1024;
volatile std::sig_atomic_t stopRequested = 0;

const std::string homeStart = R"HTML(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<title>Бронирование отелей</title>
<link rel="icon" href="data:,">
</head>
<body>
<h1>Бронирование отелей</h1>
<p>Отель «Орбита» встречает гостей панорамным остеклением и подсветкой фасада.
Из номеров открывается вид на вечерний город.
Чтобы подобрать номер, определите даты поездки и количество гостей.
Перед бронированием уточните, включён ли в стоимость завтрак.
Если планы могут измениться, проверьте условия отмены брони.</p>
<img src="/img1.png" alt="Фасад отеля" width="320">
<img src="/img2.png" alt="Гостиничный номер" width="320">
<h2>Запрос браузера</h2>
<pre>
)HTML";

const std::string homeEnd = R"HTML(
</pre>
<footer>Сервер на C++ администрирует: Бочко (Вариант 12)</footer>
</body>
</html>
)HTML";

void stopServer(int) {
    stopRequested = 1;
}

// такой запрос
// GET /api/something HTTP/1.1
// Host: example.com
// User-Agent: Mozilla/5.0
// Accept: application/json
void serveClient(int client) {
    char buffer[2048]; // буффер, куда складываются партиции из буффера сокета
    std::string request; // Общая строка со всем запросом
    std::string::size_type end = std::string::npos; // позиция конца заголовков

    while (end == std::string::npos && request.size() < maxHeaders) {
        if (stopRequested) {
            return; // останавливаем обработку, если сервер должен завершиться
        }

        // читаем байты из сокета
        auto count = recv(client, buffer, sizeof(buffer), 0);

        if (count < 0 && errno == EINTR) continue; // Чтение прервал сигнал
        if (count <= 0) return; // Клиент закончил передачу

        request.append(buffer, count);
        end = request.find("\r\n\r\n"); // ищет пустую строку после заголовков GET запроса (\r\n\r\n)
    }

    // начинаем формировать будущий ответ сервера
    const char* status = "200 OK";
    const char* type = "text/html; charset=UTF-8";
    std::string body;
    std::string method, path, version, extra;

    // проверка на дурака
    if (end == std::string::npos || end + 4 > maxHeaders) {
        status = "431 Request Header Fields Too Large";
        body = "Request headers too large";
    } else {
        request.resize(end); // обрезает строку до длины end
        std::istringstream firstLine(request.substr(0, request.find("\r\n")));

        // Первая строка запроса содержит метод, путь и версию HTTP
        // GET /api/something HTTP/1.1
        if (!(firstLine >> method >> path >> version) ||
            firstLine >> extra ||
            path[0] != '/' ||
            (version != "HTTP/1.0" && version != "HTTP/1.1")
        ) {
            status = "400 Bad Request";
            body = "Bad Request";
        } else if (method != "GET" && method != "HEAD") {
            status = "501 Not Implemented";
            body = "Method not implemented";
        } else {
            std::cout << method << ' ' << path << ' ' << version << std::endl;
            path = path.substr(0, path.find('?'));

            if (path == "/") {
                body = body = homeStart + request + homeEnd;
            } else if (path == "/img1.png" || path == "/img2.png") {
                // Убираем начальный слеш и читаем PNG из текущей папки.
                std::ifstream image(path.substr(1), std::ios::binary | std::ios::ate); // читаем с конца (поток)
                if (!image) {
                    status = "404 Not Found";
                    body = "<h1>Изображение не найдено</h1>";
                } else {
                    auto size = image.tellg(); // возвращает текущую позицию чтения
                    if (size > 0) {
                        // делает длину строки равной размеру изображения
                        // размер которого в size, поэтому там читаем с конца
                        body.resize(static_cast<std::size_t>(size));
                    }

                    image.seekg(0); // переносим позицию чтения обратно в начало файла

                    if (size > 0 && image.read(body.data(), size)) {
                        type = "image/png";
                    } else {
                        status = "500 Internal Server Error";
                        body = "<h1>Ошибка чтения файла</h1>";
                    }
                }
            } else {
                status = "404 Not Found";
                body = R"HTML(
                    <!doctype html>
                    <html lang="ru">
                    <meta charset="utf-8">
                    <title>404 Not Found</title>
                    <h1>404 Not Found</h1>
                    <p>Запрошенная страница не найдена.</p>
                    <p><a href="/">Вернуться на главную</a></p>
                    </html>
                )HTML";
            }
        }
    }

    // Собираем ответ
    std::ostringstream response;

    response << "HTTP/1.1 " << status << "\r\n";
    std::time_t now = std::time(nullptr);

    const std::tm* utc = std::gmtime(&now);
    char date[64];
    if (utc && std::strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", utc)) {
        response << "Date: " << date << "\r\n";
    }

    response << "Content-Type: " << type << "\r\n"
             << "Content-Length: " << body.size() << "\r\n"
             << "Connection: close\r\n\r\n";

    if (method != "HEAD") {
        response << body;
    }

    const std::string bytes = response.str(); // вся собранная строка
    std::size_t sent = 0; // сколько отправили

    // отправляем пока sent < size, т.е. пока ядро не приняло все байты
    while (sent < bytes.size()) {
        auto count = send(client, bytes.data() + sent, bytes.size() - sent, 0);

        if (count < 0 && errno == EINTR && !stopRequested) continue;
        if (count <= 0) return;

        sent += count;
    }

    shutdown(client, SHUT_WR);
}

int main() {
    // Обработка сигналов завершения
    if (std::signal(SIGINT, stopServer) == SIG_ERR ||
        std::signal(SIGTERM, stopServer) == SIG_ERR ||
        std::signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        std::perror("signal"); // выводит причину последней системной ошибки
        return 1;
    }

    // Просим ядро линукс создать слушающий tcp сокет
    // AF_INET - ipv4 адреса используем
    // SOCK_STREAM - (тип передачи) двусторонний поток байтов
    // IPPROTO_TCP - конкретно используем TCP
    int server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); // возвращает файловый дескриптор
    if (server < 0) {
        std::perror("socket");
        return 1;
    }

    // заполняем адрес, который потом передадим в bind() (0.0.0.0:8000)
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    int reuse = 1;
    timeval timeout{2};
    if (
        setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0 ||
        setsockopt(server, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0 ||
        bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0 ||
        listen(server, SOMAXCONN) < 0
    ) {
        std::perror("Настройка сервера");
        close(server);
        return 1;
    }

    std::cout << "HTTP server стартанул на http://127.0.0.1:"
              << port << "/\n" << std::flush;

    int result = 0;
    while (!stopRequested) {
        // Принимаем одного клиента.
        int client = accept(server, nullptr, nullptr);
        if (client < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == ECONNABORTED) {
                continue;
            } else {
                std::perror("accept");
                result = 1;
                break;
            }
        }

        // Тайм-ауты чтения и отправки не дают одному клиенту надолго занять сервер.
        if (setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0 &&
            setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) == 0) {
            serveClient(client);
        }
        close(client);
    }

    close(server);
    std::cout << "Сервер остановлен\n";
    return result;
}
