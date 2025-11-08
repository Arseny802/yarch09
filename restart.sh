#!/bin/bash
echo "Остановка и удаление контейнеров и томов..."
docker-compose down --volumes --remove-orphans

echo "Удаление локальных данных (на всякий случай)..."
rm -rf ./postgres-keycloak-data
rm -rf ./ldap/data
rm -rf ./ldap/slapd.d

echo "Удаление именованных томов..."
docker volume rm $(docker volume ls -q | grep keycloak) 2>/dev/null || true

echo "Пересборка и запуск..."
docker-compose up --build
