FROM quay.io/keycloak/keycloak:21.1 AS builder

ARG PORT=8080
ARG HOSTNAME=keycloak
ARG HOSTNAME_FRONTEND=localhost
ENV PORT=$PORT
ENV HOSTNAME=$HOSTNAME
ENV HOSTNAME_FRONTEND=$HOSTNAME_FRONTEND

# Устанавливаем переменные окружения — они применятся при сборке
ENV KC_DB=postgres
ENV KC_DB_URL=jdbc:postgresql://keycloak_db:5432/keycloak_db
ENV KC_DB_USERNAME=keycloak_user
ENV KC_DB_PASSWORD=keycloak_password
ENV KC_HOSTNAME=$HOSTNAME
ENV KC_HOSTNAME_FRONTEND_URL="http://$HOSTNAME_FRONTEND:$PORT"
ENV KC_HOSTNAME_STRICT=false
ENV KC_HOSTNAME_STRICT_HTTPS=false
ENV KC_FEATURES=token-exchange
ENV KC_HTTP_ENABLED=true

# Копируем realm-файл
COPY ./realm-export.json /opt/keycloak/data/import/realm-export.json

# Выполняем build — применяет все настройки и импортирует realm
RUN /opt/keycloak/bin/kc.sh build

# Финальный образ — просто запускается
FROM quay.io/keycloak/keycloak:21.1

# Копируем уже собранный сервер из builder
COPY --from=builder /opt/keycloak/ /opt/keycloak/

# Порты
EXPOSE $PORT

# Запуск
CMD ["start-dev --import-realm"]
