const express = require('express');
const path = require('node:path');

const app = express();
const host = '0.0.0.0';
const port = 3000;

app.use(express.static(path.join(__dirname, 'public')));

function page(title, content) {
  return `<!doctype html>
<html lang="ru">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>${title}</title>
</head>
<body>
  <nav>
    <a href="/">Главная</a>
    <a href="/about">О проекте</a>
  </nav>
  <main>
    ${content}
  </main>
  <footer>Сервер администрирует: Бочко (Вариант 12)</footer>
</body>
</html>`;
}

app.get('/', (req, res) => {
  res.send(page('Бронирование отелей', `
    <h1>Бронирование отелей</h1>
    <p>Отель «Орбита» встречает гостей панорамным остеклением и подсветкой фасада.
    В номерах можно настроить освещение и отдохнуть с видом на вечерний город.
    Чтобы подобрать номер, определите даты поездки и количество гостей.
    Перед бронированием проверьте, включён ли в стоимость завтрак.
    Если планы могут измениться, выбирайте тариф с бесплатной отменой.</p>
    <figure>
      <img src="/img1.png" alt="Фасад отеля с панорамным остеклением" width="700">
      <figcaption>Фасад отеля</figcaption>
    </figure>
    <figure>
      <img src="/img2.png" alt="Номер с двуспальной кроватью" width="700">
      <figcaption>Гостиничный номер</figcaption>
    </figure>`));
});

app.get('/about', (req, res) => {
  res.send(page('О проекте', `
    <h1>О проекте</h1>
    <p>Разработчик: Денис Бочко</p>
    <p>Группа: ВИАС31</p>
    <p>Вариант 12 Бронирование отелей</p>
    <p>Стек: Node.js, Express.js, JavaScript и HTML</p>`));
});

app.use((req, res) => {
  res.status(404).send(page('404 Страница не найдена', `
    <h1>404 Страница не найдена</h1>
    <p>Проверьте адрес или <a href="/">вернитесь на главную</a>.</p>`));
});

app.listen(port, host, (error) => {
  if (error) throw error;
  console.log(`Сервер запущен на http://localhost:${port}`);
});

/*
docker run -d --rm --init --name lab8-site -p 127.0.0.1:3000:3000 `
  --mount "type=bind,source=$($PWD.Path),target=/source,readonly" `
  node:22 sh -c 'mkdir -p /app && cp -R /source/. /app/ && cd /app && npm ci && exec npm start'

docker stop lab8-site
*/
s
