CREATE TABLE IF NOT EXISTS customers (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255),
    age INT,
    gender VARCHAR(10),
    email VARCHAR(255),
    country VARCHAR(100)
);

COPY customers(id, name, age, gender, email, country)
FROM '/docker-entrypoint-initdb.d/dim_customers.csv'
DELIMITER ','
CSV HEADER;
