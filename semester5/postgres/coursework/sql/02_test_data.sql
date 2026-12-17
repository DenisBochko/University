BEGIN;

SET LOCAL TIME ZONE 'Europe/Moscow';

-- Первая загрузка после создания таблиц. SERIAL выдаёт ID начиная с 1.
INSERT INTO factory.product_types (name)
VALUES
    ('пальто женское'),
    ('футболка'),
    ('носки'),
    ('костюм женский');

INSERT INTO factory.models (product_type_id, name, unit_price)
VALUES
    (1, 'Аврора', 14990.00),
    (1, 'Веста', 11990.00),
    (1, 'Селена', 10990.00),
    (1, 'Лада', 8990.00),
    (1, 'Ольга', 7990.00),
    (2, 'Базовая', 790.00),
    (2, 'Спорт', 1090.00),
    (2, 'Город', 990.00),
    (2, 'Линия', 890.00),
    (2, 'Летняя', 690.00),
    (3, 'Классика', 190.00),
    (3, 'Тёплые', 290.00);

-- Отрицательное смещение даёт дату прошлого месяца.
-- Даты текущего месяца ограничены днём запуска.
INSERT INTO factory.receipts (model_id, receipt_date, quantity)
VALUES
    (1, DATE_TRUNC('month', CURRENT_DATE)::DATE - 17, 20),
    (1, DATE_TRUNC('month', CURRENT_DATE)::DATE - 3, 15),
    (2, DATE_TRUNC('month', CURRENT_DATE)::DATE - 9, 8),
    (3, DATE_TRUNC('month', CURRENT_DATE)::DATE - 8, 10),
    (4, DATE_TRUNC('month', CURRENT_DATE)::DATE - 7, 12),
    (5, DATE_TRUNC('month', CURRENT_DATE)::DATE - 6, 9),
    (6, DATE_TRUNC('month', CURRENT_DATE)::DATE, 30),
    (6, LEAST(DATE_TRUNC('month', CURRENT_DATE)::DATE + 1, CURRENT_DATE), 25),
    (7, DATE_TRUNC('month', CURRENT_DATE)::DATE - 4, 18),
    (7, LEAST(DATE_TRUNC('month', CURRENT_DATE)::DATE + 1, CURRENT_DATE), 20),
    (8, DATE_TRUNC('month', CURRENT_DATE)::DATE - 4, 16),
    (9, LEAST(DATE_TRUNC('month', CURRENT_DATE)::DATE + 1, CURRENT_DATE), 22),
    (10, DATE_TRUNC('month', CURRENT_DATE)::DATE - 2, 11),
    (11, DATE_TRUNC('month', CURRENT_DATE)::DATE - 2, 40),
    (12, DATE_TRUNC('month', CURRENT_DATE)::DATE, 35);

COMMIT;
