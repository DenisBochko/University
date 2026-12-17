BEGIN;

SET LOCAL TIME ZONE 'Europe/Moscow';

-- Задание 1. Количество моделей каждого вида.
SELECT p.name AS "Вид товара", COUNT(m.model_id) AS "Моделей"
FROM factory.product_types AS p
LEFT JOIN factory.models AS m USING (product_type_id)
GROUP BY p.product_type_id, p.name
ORDER BY p.name;

-- Задание 2. Виды с пятью и более моделями.
SELECT p.name AS "Вид товара", COUNT(m.model_id) AS "Моделей"
FROM factory.product_types AS p
JOIN factory.models AS m USING (product_type_id)
GROUP BY p.product_type_id, p.name
HAVING COUNT(m.model_id) >= 5
ORDER BY p.name;

-- Задание 3. Все виды с максимальным числом моделей.
WITH model_counts AS (
    SELECT p.name, COUNT(m.model_id) AS model_count
    FROM factory.product_types AS p
    LEFT JOIN factory.models AS m USING (product_type_id)
    GROUP BY p.product_type_id, p.name
)
SELECT name AS "Вид товара", model_count AS "Моделей"
FROM model_counts
WHERE model_count = (SELECT MAX(model_count) FROM model_counts)
ORDER BY name;

-- Задание 4. Модели футболок с поступлениями в этом месяце.
WITH month_start AS (
    SELECT CAST(DATE_TRUNC('month', CURRENT_DATE) AS DATE) AS day
)
SELECT m.name AS "Модель"
FROM factory.models AS m
JOIN factory.product_types AS p USING (product_type_id)
CROSS JOIN month_start AS d
WHERE p.name = 'футболка'
  AND EXISTS (
      SELECT 1 FROM factory.receipts AS r
      WHERE r.model_id = m.model_id
        AND r.receipt_date >= d.day
        AND r.receipt_date < d.day + INTERVAL '1 month'
  )
ORDER BY m.name, m.model_id;

-- Задание 5. Виды без моделей.
SELECT p.name AS "Вид товара"
FROM factory.product_types AS p
WHERE NOT EXISTS (
    SELECT 1 FROM factory.models AS m
    WHERE m.product_type_id = p.product_type_id
)
ORDER BY p.name;

-- Задание 6. Модель с наибольшей ценой.
SELECT name AS "Модель", unit_price AS "Цена модели"
FROM factory.models
WHERE unit_price = (SELECT MAX(unit_price) FROM factory.models)
ORDER BY name, model_id;

-- Задание 7. Женские пальто по убыванию цены.
SELECT m.name AS "Модель", m.unit_price AS "Цена модели"
FROM factory.models AS m
JOIN factory.product_types AS p USING (product_type_id)
WHERE p.name = 'пальто женское'
ORDER BY m.unit_price DESC, m.name, m.model_id;

-- Задание 8. Общий список, включая виды без моделей.
SELECT p.name AS "Наименование товара",
       m.name AS "Наименование модели",
       m.unit_price AS "Цена модели"
FROM factory.product_types AS p
LEFT JOIN factory.models AS m USING (product_type_id)
ORDER BY p.name, m.name, m.model_id;

-- Задание 9. Ведомость поступлений на склад.
CREATE OR REPLACE VIEW factory.receipt_report AS
SELECT p.name AS "Вид товара",
       m.name AS "Модель",
       r.receipt_date AS "Дата поступления модели",
       m.unit_price AS "Цена модели",
       r.quantity AS "Количество",
       m.unit_price * r.quantity AS "Сумма"
FROM factory.receipts AS r
JOIN factory.models AS m USING (model_id)
JOIN factory.product_types AS p USING (product_type_id);

SELECT * FROM factory.receipt_report
ORDER BY "Дата поступления модели", "Вид товара", "Модель";

-- Задание 10. Удаление моделей вида «носки».
WITH removed AS (
    DELETE FROM factory.models AS m
    USING factory.product_types AS p
    WHERE m.product_type_id = p.product_type_id
      AND p.name = 'носки'
    RETURNING m.name
)
SELECT name AS "Удалённая модель"
FROM removed
ORDER BY name;

-- Контроль удаления.
SELECT (
           SELECT COUNT(*) FROM factory.product_types
           WHERE name = 'носки'
       ) AS "Вид в справочнике",
       (
           SELECT COUNT(*) FROM factory.models AS m
           JOIN factory.product_types AS p USING (product_type_id)
           WHERE p.name = 'носки'
       ) AS "Моделей вида осталось",
       (
           SELECT COUNT(*) FROM factory.receipts
       ) AS "Всего поступлений осталось";

-- Контроль моделей без поступлений.
SELECT m.name AS "Модель без поступлений"
FROM factory.models AS m
WHERE NOT EXISTS (
    SELECT 1
    FROM factory.receipts AS r
    WHERE r.model_id = m.model_id
)
ORDER BY m.name, m.model_id;

COMMIT;
