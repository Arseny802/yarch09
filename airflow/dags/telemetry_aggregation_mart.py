from datetime import datetime, timedelta
from airflow import DAG
from airflow.operators.empty import EmptyOperator
from airflow.sensors.external_task import ExternalTaskSensor
from airflow.operators.python_operator import PythonOperator
from airflow_clickhouse_plugin.hooks.clickhouse import ClickHouseHook

default_args = {
    "owner": "data_engineer",
    "depends_on_past": False,
    "start_date": datetime(2025, 4, 5),
    "retries": 1,
    "retry_delay": timedelta(minutes=5),
}

dag = DAG(
    "telemetry_aggregation_mart",
    default_args=default_args,
    description="1. Создание MV, 2. Backfill, 3. Ежедневная агрегация",
    schedule_interval="0 2 * * *",
    catchup=False,
    tags=["etl", "telemetry", "olap", "backfill"],
    is_paused_upon_creation=False,
)


def check_dim_customers_exists(**kwargs):
    from airflow_clickhouse_plugin.hooks.clickhouse import ClickHouseHook

    hook = ClickHouseHook(clickhouse_conn_id="clickhouse_conn")
    result = hook.execute("EXISTS TABLE dim_customers")
    if not result or result[0][0] == 0:
        raise ValueError(
            "Таблица dim_customers не существует. Выполните сначала crm_cdc_to_clickhouse."
        )


wait_for_cdc = PythonOperator(
    task_id="wait_for_crm_cdc",
    python_callable=check_dim_customers_exists,
    dag=dag,
)


# Хук для ClickHouse
def get_ch_hook():
    return ClickHouseHook(clickhouse_conn_id="clickhouse_conn")


# --- TASK 1: Создать таблицу и MV, если не существует ---
def create_summary_table_and_mv(**kwargs):
    hook = get_ch_hook()

    # 1. Создаём витрину
    hook.execute(
        """
    CREATE TABLE IF NOT EXISTS patient_activity_summary (
        user_id UInt32,
        name String,
        age UInt8,
        gender String,
        email String,
        country String,
        date Date,
        total_signals UInt64,
        avg_signal_duration_ms Float32,
        avg_signal_amplitude Float32,
        max_signal_frequency UInt32,
        last_signal_time DateTime,
        unique_muscles_used Array(String),
        total_muscle_activations UInt64,
        active_hours UInt8,
        last_updated DateTime DEFAULT now()
    ) ENGINE = ReplacingMergeTree(last_updated)
    PARTITION BY toYYYYMM(date)
    ORDER BY (user_id, date)
    """
    )

    # 2. Создаём MV (без AS SELECT — только как потребитель)
    # (Мы не хотим, чтобы он начал читать всю историю при создании)
    hook.execute(
        """
    CREATE MATERIALIZED VIEW IF NOT EXISTS patient_activity_summary_mv
    TO patient_activity_summary
    AS
    SELECT
        c.id AS user_id,
        c.name,
        c.age,
        c.gender,
        c.email,
        c.country,
        toDate(e.timestamp) AS date,
        count() AS total_signals,
        avg(toUInt64(e.signal_duration_ms)) AS avg_signal_duration_ms,
        avg(e.signal_amplitude_avg) AS avg_signal_amplitude,
        max(e.signal_frequency_hz) AS max_signal_frequency,
        max(e.timestamp) AS last_signal_time,
        groupUniqArray(e.muscle_group) AS unique_muscles_used,
        count() AS total_muscle_activations,
        length(groupUniqArray(toHour(e.timestamp))) AS active_hours,
        now() AS last_updated
    FROM emg_sensor_raw e
    INNER JOIN dim_customers c ON e.user_id = c.id
    WHERE 1 = 0
    GROUP BY 
        c.id, 
        c.name, 
        c.age, 
        c.gender, 
        c.email, 
        c.country, 
        toDate(e.timestamp)
    """
    )


create_table_and_mv = PythonOperator(
    task_id="create_table_and_mv",
    python_callable=create_summary_table_and_mv,
    dag=dag,
)


# --- TASK 2: Backfill за последние N дней ---
def backfill_activity_summary(**kwargs):
    hook = get_ch_hook()

    days_back = 365
    end_date = datetime.now().date() - timedelta(days=1)
    start_date = end_date - timedelta(days=days_back - 1)

    current_date = start_date
    while current_date <= end_date:
        date_str = current_date.strftime("%Y-%m-%d")
        print(f"Backfill: обработка дня {date_str}")

        sql = """
        INSERT INTO patient_activity_summary (
            user_id,
            name,
            age,
            gender,
            email,
            country,
            date,
            total_signals,
            avg_signal_duration_ms,
            avg_signal_amplitude,
            max_signal_frequency,
            last_signal_time,
            unique_muscles_used,
            total_muscle_activations,
            active_hours,
            last_updated
        )
        SELECT
            c.id AS user_id,
            c.name,
            c.age,
            c.gender,
            c.email,
            c.country,
            toDate(e.timestamp) AS date,
            count() AS total_signals,
            avg(toUInt64(e.signal_duration_ms)) AS avg_signal_duration_ms,
            avg(e.signal_amplitude_avg) AS avg_signal_amplitude,
            max(e.signal_frequency_hz) AS max_signal_frequency,
            max(e.timestamp) AS last_signal_time,
            groupUniqArray(e.muscle_group) AS unique_muscles_used,
            count() AS total_muscle_activations,
            length(groupUniqArray(toHour(e.timestamp))) AS active_hours,
            now() AS last_updated
        FROM emg_sensor_raw e
        INNER JOIN dim_customers c ON e.user_id = c.id
        WHERE toDate(e.timestamp) = %(target_date)s
        GROUP BY
            c.id,
            c.name,
            c.age,
            c.gender,
            c.email,
            c.country,
            toDate(e.timestamp)
        """

        hook.execute(sql, {"target_date": date_str})
        current_date += timedelta(days=1)

    print(f"✅ Backfill завершён: {start_date} — {end_date}")


backfill_task = PythonOperator(
    task_id="backfill_activity_summary",
    python_callable=backfill_activity_summary,
    dag=dag,
)


# --- TASK 3: Ежедневная агрегация (уже была) ---
def aggregate_yesterday(**kwargs):
    from datetime import date

    hook = get_ch_hook()
    yesterday = (date.today() - timedelta(days=1)).strftime("%Y-%m-%d")

    sql = """
    INSERT INTO patient_activity_summary (
        user_id,
        name,
        age,
        gender,
        email,
        country,
        date,
        total_signals,
        avg_signal_duration_ms,
        avg_signal_amplitude,
        max_signal_frequency,
        last_signal_time,
        unique_muscles_used,
        total_muscle_activations,
        active_hours
    )
    SELECT
        c.id AS user_id,
        c.name,
        c.age,
        c.gender,
        c.email,
        c.country,
        toDate(e.timestamp) AS date,
        count() AS total_signals,
        avg(toUInt64(e.signal_duration_ms)) AS avg_signal_duration_ms,
        avg(e.signal_amplitude_avg) AS avg_signal_amplitude,
        max(e.signal_frequency_hz) AS max_signal_frequency,
        max(e.timestamp) AS last_signal_time,
        groupUniqArray(e.muscle_group) AS unique_muscles_used,
        count() AS total_muscle_activations,
        length(groupUniqArray(toHour(e.timestamp))) AS active_hours
    FROM emg_sensor_raw e
    INNER JOIN dim_customers c ON e.user_id = c.id
    WHERE toDate(e.timestamp) = %(target_date)s
    GROUP BY
        c.id, c.name, c.age, c.gender, c.email, c.country, toDate(e.timestamp)
    """
    hook.execute(sql, {"target_date": yesterday})


aggregate_task = PythonOperator(
    task_id="aggregate_yesterday",
    python_callable=aggregate_yesterday,
    dag=dag,
)

# === Граф зависимостей ===
create_table_and_mv >> wait_for_cdc >> backfill_task >> aggregate_task
