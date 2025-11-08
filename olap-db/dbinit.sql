CREATE TABLE IF NOT EXISTS emg_sensor_raw (
    user_id UInt32,
    device_id String,                 -- Уникальный ID протеза
    prosthesis_type String,           -- Тип протеза: рука, нога и т.п.
    muscle_group String,              -- Группа мышц: бицепс, трицепс и т.д.
    signal_raw Array(Float32),        -- Массив сырых значений сигнала (в мВ)
    signal_frequency_hz UInt32,       -- Частота сэмплирования (например, 1000 Гц)
    signal_duration_ms UInt32,        -- Длительность сигнала в миллисекундах
    signal_amplitude_avg Decimal(5,2), -- Средняя амплитуда за период
    signal_amplitude_peak Decimal(5,2),-- Пиковая амплитуда
    noise_level Decimal(4,2),          -- Уровень шума (оценивается на устройстве)
    timestamp DateTime,                -- Время начала сигнала (UTC)
    activity_label String DEFAULT ''   -- Метка активности (например, "сжатие кисти")
) ENGINE = MergeTree()
ORDER BY (user_id, timestamp)
PARTITION BY toYYYYMM(timestamp);

INSERT INTO emg_sensor_raw
SELECT *
FROM file('emg_sensor_raw.csv', 'CSV');


CREATE TABLE IF NOT EXISTS prosthesis_events (
    user_id UInt32,
    device_id String,
    event_type String,                    -- low_battery, reset, fall_detected
    event_value Nullable(String),
    timestamp DateTime
) ENGINE = MergeTree()
ORDER BY (user_id, timestamp);

INSERT INTO prosthesis_events
SELECT *
FROM file('prosthesis_events.csv', 'CSV');

