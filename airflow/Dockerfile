FROM apache/airflow:2.9.3

ARG AIRFLOW_UID=50000
ENV AIRFLOW_UID=${AIRFLOW_UID}

COPY requirements.txt /tmp/requirements.txt
RUN pip install --no-cache-dir -r /tmp/requirements.txt
