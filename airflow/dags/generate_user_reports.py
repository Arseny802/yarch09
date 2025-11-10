from datetime import datetime, timedelta
from airflow import DAG
from airflow.operators.python_operator import PythonOperator
from airflow_clickhouse_plugin.hooks.clickhouse import ClickHouseHook
from minio import Minio
from minio.error import S3Error
import pandas as pd
from io import StringIO, BytesIO

import os

# Конфиг MinIO
MINIO_ENDPOINT = "minio:9000"
MINIO_ACCESS_KEY = "minio_user"
MINIO_SECRET_KEY = "minio_password"
MINIO_BUCKET = "reports"
MINIO_SECURE = False  # Для dev


# Подключение к MinIO
def get_minio_client():
    return Minio(
        MINIO_ENDPOINT,
        access_key=MINIO_ACCESS_KEY,
        secret_key=MINIO_SECRET_KEY,
        secure=MINIO_SECURE,
    )


default_args = {
    "owner": "data_engineer",
    "depends_on_past": False,
    "start_date": datetime(2025, 4, 5),
    "retries": 1,
    "retry_delay": timedelta(minutes=5),
}

dag = DAG(
    "generate_user_reports",
    default_args=default_args,
    description="Генерирует персональные отчёты пользователей и сохраняет в MinIO",
    schedule_interval="@daily",
    catchup=False,
    tags=["etl", "reports", "user"],
    is_paused_upon_creation=False,
)


def create_user_report_table(**kwargs):
    """Создаём таблицу, если не существует"""
    hook = ClickHouseHook(clickhouse_conn_id="clickhouse_conn")
    hook.execute(
        """
    CREATE TABLE IF NOT EXISTS user_daily_report_detail (
        date Date,
        user_id UInt32,
        name String,
        age UInt8,
        gender String,
        email String,
        country String,
        total_signals UInt64,
        avg_signal_amplitude Float32,
        max_signal_frequency UInt32,
        active_hours UInt8,
        muscle_groups_count UInt64,
        muscles_used String,
        event_type String DEFAULT '',
        event_value String DEFAULT '',
        event_timestamp DateTime DEFAULT '1970-01-01 00:00:00',
        last_updated DateTime DEFAULT now()
    ) ENGINE = MergeTree()
    ORDER BY (user_id, date, event_timestamp);
    """
    )


create_table = PythonOperator(
    task_id="create_user_report_table",
    python_callable=create_user_report_table,
    dag=dag,
)


def generate_and_upload_reports(**kwargs):
    hook = ClickHouseHook(clickhouse_conn_id="clickhouse_conn")
    minio_client = get_minio_client()

    # Проверим бакет
    if not minio_client.bucket_exists(MINIO_BUCKET):
        minio_client.make_bucket(MINIO_BUCKET)

    # Получаем "клиент" (это clickhouse-driver.Client)
    try:
        client = hook.get_conn()
    except Exception as e:
        print(f"❌ Ошибка подключения к ClickHouse: {e}")
        return

    # Получаем пользователей
    try:
        result = client.execute(
            "SELECT DISTINCT user_id FROM patient_activity_summary WHERE user_id IS NOT NULL"
        )
        if not result:
            print("⚠️ Нет пользователей в patient_activity_summary")
            return
        users = [row[0] for row in result]
    except Exception as e:
        print(f"❌ Ошибка получения пользователей: {e}")
        return

    columns = [
        "date",
        "user_id",
        "name",
        "age",
        "gender",
        "email",
        "country",
        "total_signals",
        "avg_signal_amplitude",
        "max_signal_frequency",
        "active_hours",
        "muscle_groups_count",
        "muscles_used",
        "event_type",
        "event_value",
        "event_timestamp",
    ]

    for user_id in users:
        print(f"Обработка user_id = {user_id}")

        sql = f"""
        SELECT
            p.date,
            c.id AS user_id,
            c.name,
            c.age,
            c.gender,
            c.email,
            c.country,
            p.total_signals,
            round(p.avg_signal_amplitude, 2) AS avg_signal_amplitude,
            p.max_signal_frequency,
            p.active_hours,
            length(p.unique_muscles_used) AS muscle_groups_count,
            toString(p.unique_muscles_used) AS muscles_used,
            e.event_type,
            e.event_value,
            e.timestamp AS event_timestamp
        FROM patient_activity_summary p
        INNER JOIN dim_customers c ON p.user_id = c.id
        LEFT JOIN prosthesis_events e ON p.user_id = e.user_id AND p.date = toDate(e.timestamp)
        WHERE p.user_id = {user_id}
        ORDER BY p.date DESC, e.timestamp DESC
        """

        try:
            data = client.execute(sql)
            if not data:
                print(f"⚠️ Нет данных для user_id={user_id}")
                continue
        except Exception as e:
            print(f"❌ Ошибка выполнения SQL для user_id={user_id}: {e}")
            continue

        # Преобразуем в DataFrame
        df = pd.DataFrame(data, columns=columns)

        # CSV
        csv_buffer = StringIO()
        df.to_csv(csv_buffer, index=False)
        csv_data = csv_buffer.getvalue()

        date_str = datetime.now().strftime("%Y-%m-%d")
        file_name = f"reports/user_{user_id}_{date_str}.csv"

        # MinIO
        try:
            csv_bytes = BytesIO(csv_data.encode("utf-8"))
            minio_client.put_object(
                bucket_name=MINIO_BUCKET,
                object_name=file_name,
                data=csv_bytes,
                length=csv_bytes.getbuffer().nbytes,
                content_type="text/csv",
            )
            print(f"✅ Отчёт сохранён: {file_name}")
        except Exception as e:
            print(f"❌ Ошибка MinIO: {e}")

        # ClickHouse
        try:
            df["event_type"] = df["event_type"].fillna("")
            df["event_value"] = df["event_value"].fillna("")
            rows = [
                tuple(row) + (datetime.now(),) for row in df.itertuples(index=False)
            ]
            client.execute("INSERT INTO user_daily_report_detail VALUES", rows)
            print(f"✅ Данные вставлены в ClickHouse для user_id={user_id}")
        except Exception as e:
            print(f"❌ Ошибка вставки в ClickHouse: {e}")


generate_reports = PythonOperator(
    task_id="generate_and_upload_reports",
    python_callable=generate_and_upload_reports,
    dag=dag,
)

# === Граф зависимостей ===
create_table >> generate_reports
