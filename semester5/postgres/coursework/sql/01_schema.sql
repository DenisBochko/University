BEGIN;

CREATE SCHEMA factory;

CREATE TABLE factory.product_types (
    product_type_id SERIAL PRIMARY KEY,
    name TEXT NOT NULL UNIQUE
);

CREATE TABLE factory.models (
    model_id SERIAL PRIMARY KEY,
    product_type_id INT NOT NULL REFERENCES factory.product_types(product_type_id),
    name TEXT NOT NULL,
    unit_price NUMERIC(10,2) NOT NULL CHECK (unit_price > 0 AND unit_price <> 'NaN')
);

CREATE TABLE factory.receipts (
    receipt_id SERIAL PRIMARY KEY,
    model_id INT NOT NULL REFERENCES factory.models(model_id) ON DELETE CASCADE,
    receipt_date DATE NOT NULL,
    quantity INT NOT NULL CHECK (quantity > 0)
);

COMMIT;
