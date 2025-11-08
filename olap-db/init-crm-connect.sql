-- 1. Kafka-таблица
DROP TABLE IF EXISTS kafka_customers_queue;
CREATE TABLE IF NOT EXISTS kafka_customers_queue (
    id UInt32,
    name String,
    age UInt8,
    gender String,
    email String,
    country String,
    __deleted String
) ENGINE = Kafka
SETTINGS
    kafka_broker_list = 'kafka:9092',
    kafka_topic_list = 'crm-postgres.public.customers-cdc',
    kafka_group_name = 'clickhouse_customers_group',
    kafka_format = 'JSONEachRow',
    kafka_row_delimiter = '\n',
    kafka_skip_broken_messages = 1000;

-- 2. Целевая таблица
DROP TABLE IF EXISTS dim_customers;
CREATE TABLE IF NOT EXISTS dim_customers (
    id UInt32,
    name String,
    age UInt8,
    gender String,
    email String,
    country String,
    _sign Int8 DEFAULT 1,
    _version UInt64 DEFAULT 1
) ENGINE = ReplacingMergeTree(_version)
ORDER BY id;

-- 3. Материализованное представление
CREATE MATERIALIZED VIEW IF NOT EXISTS mv_kafka_to_dim_customers
TO dim_customers
AS SELECT
    id,
    name,
    age,
    gender,
    email,
    country,
    -- Если __deleted = "true" → _sign = -1, иначе +1
    if(__deleted = 'true', -1, 1) AS _sign,
    now() AS _version
FROM kafka_customers_queue
WHERE id IS NOT NULL;
