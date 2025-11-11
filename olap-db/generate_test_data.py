#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import csv
import random
from datetime import datetime, timedelta

# -----------------------------
# ПАРАМЕТРЫ ГЕНЕРАЦИИ
# -----------------------------
NUM_USERS = 75
NUM_TOTAL_RECORDS = 25000
START_DATE = datetime(2024, 10, 1)
END_DATE = datetime(2025, 12, 31)

# Доступные типы протезов с категориями
PROSTHESIS_CATEGORIES = {
    "arm": ["arm_transradial", "arm_transhumeral"],
    "hand": ["hand_partial"],
    "leg": ["leg_transtibial", "leg_transfemoral"],
    "foot": ["foot_partial"],
}

# Соответствие: категория → группы мышц
MUSCLE_GROUPS = {
    "arm_transradial": [
        "flexor_digitorum",
        "extensor_digitorum",
        "biceps_brachii",
        "brachioradialis",
    ],
    "arm_transhumeral": [
        "biceps_brachii",
        "triceps_brachii",
        "deltoid_anterior",
        "pectoralis_major",
    ],
    "hand_partial": ["flexor_digitorum", "extensor_digitorum"],
    "leg_transtibial": [
        "quadriceps_femoris",
        "hamstrings",
        "tibialis_anterior",
        "gastrocnemius",
    ],
    "leg_transfemoral": [
        "quadriceps_femoris",
        "hamstrings",
        "gluteus_maximus",
        "gluteus_medius",
    ],
    "foot_partial": ["tibialis_anterior", "gastrocnemius", "soleus"],
}

# Активности по типу
ACTIVITY_LABELS = {
    "arm_transradial": ["grip", "release", "rotate_pronation", "rotate_supination"],
    "arm_transhumeral": ["elbow_bend", "shoulder_flex", "shoulder_abduct"],
    "hand_partial": ["partial_grip", "thumb_oppose"],
    "leg_transtibial": ["step", "stance", "toe_lift", "heel_strike"],
    "leg_transfemoral": ["step", "stance", "climb_stairs", "sit_stand"],
    "foot_partial": ["toe_lift", "push_off"],
}

# Генерация пользователей
users: list[dict] = []
user_prostheses: list[dict] = []  # Список всех протезов у пользователей

# Проблемы с кириллицей у LDAP
first_names = [
    "Иван",
    "Мария",
    "Алексей",
    "Елена",
    "Дмитрий",
    "Ольга",
    "Сергей",
    "Татьяна",
    "Анна",
    "Павел",
]
last_names = [
    "Иванов",
    "Петров",
    "Сидорова",
    "Кузнецов",
    "Смирнов",
    "Орлова",
    "Фёдоров",
    "Морозов",
    "Волкова",
    "Лебедев",
]
first_names_en = [
    "James",
    "Mary",
    "John",
    "Patricia",
    "Robert",
    "Jennifer",
    "Michael",
    "Linda",
    "William",
    "Elizabeth",
    "David",
    "Susan",
    "Richard",
    "Jessica",
    "Joseph",
    "Sarah",
    "Thomas",
    "Karen",
    "Charles",
    "Nancy",
]

last_names_en = [
    "Smith",
    "Johnson",
    "Williams",
    "Brown",
    "Jones",
    "Garcia",
    "Miller",
    "Davis",
    "Rodriguez",
    "Martinez",
    "Hernandez",
    "Lopez",
    "Gonzalez",
    "Wilson",
    "Anderson",
    "Thomas",
    "Taylor",
    "Moore",
    "Jackson",
    "Martin",
    "Lee",
    "Perez",
    "Thompson",
    "White",
    "Harris",
    "Sanchez",
    "Clark",
    "Ramirez",
    "Lewis",
    "Robinson",
]

for i in range(1, NUM_USERS + 1):
    name = f"{random.choice(first_names)} {random.choice(last_names)}"
    age = random.randint(18, 75)
    gender = random.choice(["M", "F"])
    email = f"user{i}@bionicpro.com"
    country = random.choice(["RU", "KZ", "BY", "UA", "GE"])

    # Определяем, сколько протезов и каких
    num_prostheses = random.choices([0, 1, 2], weights=[0.05, 0.65, 0.30])[
        0
    ]  # 5% без протеза, 65% — один, 30% — два

    user_types = set()
    sides = ["left", "right"]

    for _ in range(num_prostheses):
        # Выбираем категорию
        category = random.choice(list(PROSTHESIS_CATEGORIES.keys()))
        prosthesis_type = random.choice(PROSTHESIS_CATEGORIES[category])

        # Определяем сторону
        if prosthesis_type == "hand_partial":
            limb_side = random.choice(["left", "right", "bilateral"])
        elif "foot" in prosthesis_type:
            limb_side = random.choice(["left", "right", "bilateral"])
        else:
            limb_side = random.choice(sides)  # left/right для рук и ног

        user_prostheses.append(
            {
                "user_id": i,
                "prosthesis_type": prosthesis_type,
                "limb_side": limb_side,
                "device_id": f"DEV-{i:03d}-{prosthesis_type[:3].upper()}-{limb_side.upper()}",
            }
        )
        user_types.add(prosthesis_type)

    # Сохраняем пользователя
    users.append(
        {
            "id": i,
            "name": name,
            "age": age,
            "gender": gender,
            "email": email,
            "country": country,
            "prosthesis_types": list(user_types),  # может быть пустым
        }
    )

print(
    f"✅ Сгенерировано {len(users)} пользователей, из них {sum(1 for u in users if u['prosthesis_types'])} с протезами"
)


# -----------------------------
# ГЕНЕРАЦИЯ emg_sensor_raw.csv
# -----------------------------
def generate_signal_data(prosthesis_type):
    return {
        "duration_ms": random.randint(100, 1200),
        "frequency_hz": random.choice([500, 1000, 1500]),
        "amplitude_avg": round(random.uniform(1.0, 8.0), 2),
        "noise_level": round(random.uniform(0.1, 1.5), 2),
    }


with open("emg_sensor_raw.csv", "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(
        [
            "user_id",
            "device_id",
            "prosthesis_type",
            "muscle_group",
            "signal_raw",
            "signal_frequency_hz",
            "signal_duration_ms",
            "signal_amplitude_avg",
            "signal_amplitude_peak",
            "noise_level",
            "timestamp",
            "activity_label",
        ]
    )

    records_per_user = {}
    total_records = 0

    # Распределяем записи пропорционально активности протезов
    for user in users:
        if not user["prosthesis_types"]:
            continue
        # Чем больше протезов — тем активнее пользователь
        base_count = random.randint(50, 300) * len(user["prosthesis_types"])
        records_per_user[user["id"]] = base_count
        total_records += base_count

    # Нормализуем, чтобы суммарно было ~NUM_TOTAL_RECORDS
    scale = NUM_TOTAL_RECORDS / total_records
    records_per_user = {
        uid: max(1, int(cnt * scale)) for uid, cnt in records_per_user.items()
    }

    for user in users:
        user_id = user["id"]
        if user_id not in records_per_user:
            continue

        user_prosthesis_devices = [
            p for p in user_prostheses if p["user_id"] == user_id
        ]

        for _ in range(records_per_user[user_id]):
            device = random.choice(user_prosthesis_devices)
            prosthesis_type = device["prosthesis_type"]
            device_id = device["device_id"]

            muscle_group = random.choice(MUSCLE_GROUPS[prosthesis_type])
            activity_label = random.choice(ACTIVITY_LABELS[prosthesis_type])

            sig = generate_signal_data(prosthesis_type)
            amplitude_peak = round(sig["amplitude_avg"] * random.uniform(1.05, 1.3), 2)

            num_samples = max(1, int((sig["duration_ms"] / 1000) * sig["frequency_hz"]))
            signal_raw = [
                round(random.gauss(sig["amplitude_avg"], 0.5), 3)
                for _ in range(num_samples)
            ]
            signal_raw_str = f"[{','.join(map(str, signal_raw))}]"

            timestamp = START_DATE + timedelta(
                seconds=random.randint(0, int((END_DATE - START_DATE).total_seconds()))
            )

            writer.writerow(
                [
                    user_id,
                    device_id,
                    prosthesis_type,
                    muscle_group,
                    signal_raw_str,
                    sig["frequency_hz"],
                    sig["duration_ms"],
                    sig["amplitude_avg"],
                    amplitude_peak,
                    sig["noise_level"],
                    timestamp.strftime("%Y-%m-%d %H:%M:%S"),
                    activity_label,
                ]
            )

print(f"✅ Сгенерировано {NUM_TOTAL_RECORDS} строк в emg_sensor_raw.csv")

# -----------------------------
# ГЕНЕРАЦИЯ dim_customers.csv
# -----------------------------
with open("../crm-db/dim_customers.csv", "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["id", "name", "age", "gender", "email", "country"])
    for user in users:
        writer.writerow(
            [
                user["id"],
                user["name"],
                user["age"],
                user["gender"],
                user["email"],
                user["country"],
            ]
        )

print(f"✅ Сгенерировано {len(users)} строк в dim_customers.csv")

# -----------------------------
# ГЕНЕРАЦИЯ prosthesis_events.csv
# -----------------------------
EVENT_TYPES = ["low_battery", "fall_detected", "reset", "connectivity_lost"]

num_events = NUM_TOTAL_RECORDS // 25  # ~4%

with open("prosthesis_events.csv", "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["user_id", "device_id", "event_type", "event_value", "timestamp"])

    for _ in range(num_events):
        user = random.choice([u for u in users if u["prosthesis_types"]])
        user_id = user["id"]
        device = random.choice([p for p in user_prostheses if p["user_id"] == user_id])
        device_id = device["device_id"]

        event_type = random.choice(EVENT_TYPES)
        if event_type == "low_battery":
            event_value = str(random.randint(5, 15))
        elif event_type == "fall_detected":
            event_value = random.choice(["high", "medium"])
        elif event_type == "reset":
            event_value = "watchdog"
        else:
            continue

        timestamp = START_DATE + timedelta(
            seconds=random.randint(0, int((END_DATE - START_DATE).total_seconds()))
        )

        writer.writerow(
            [
                user_id,
                device_id,
                event_type,
                event_value,
                timestamp.strftime("%Y-%m-%d %H:%M:%S"),
            ]
        )

print(f"✅ Сгенерировано {num_events} строк в prosthesis_events.csv")

# -----------------------------
# ГЕНЕРАЦИЯ config.ldif (LDAP) — совместимо с bionicpro.corp
# -----------------------------
COUNTRY_TO_GROUP = {
    "RU": "ru_user",
    "KZ": "kz_user",
    "BY": "by_user",
    "UA": "ua_user",
    "GE": "ge_user",
    "DE": "de_user",  # добавлено для соответствия примеру
}

# Список всех возможных групп
ALL_ROLES = [
    "user",
    "prothetic_user",
    "administrator",
] + list(COUNTRY_TO_GROUP.values())

# Назначим несколько пользователей как "prothetic_user" (если есть протезы)
# И добавим одного администратора
ADMIN_EMAIL = "admin1@bionicpro.com"
PROSTHETIC_SPECIALIST_EMAIL = "prothetic1@bionicpro.com"

with open("../ldap/config.ldif", "w", encoding="utf-8") as f:
    # === Создаём структуру ===
    f.write("dn: ou=People,dc=bionicpro,dc=corp\n")
    f.write("objectClass: top\n")
    f.write("objectClass: organizationalUnit\n")
    f.write("ou: People\n")
    f.write("\n")

    f.write("dn: ou=Roles,dc=bionicpro,dc=corp\n")
    f.write("objectClass: top\n")
    f.write("objectClass: organizationalUnit\n")
    f.write("ou: Roles\n")
    f.write("\n")

    # === Генерация пользователей ===
    users_ldif = []
    prothetic_uids = []
    country_uids: dict = {group: [] for group in COUNTRY_TO_GROUP.values()}
    regular_user_uids = []

    for user in users:
        full_name = user["name"]
        name_parts = full_name.split(" ")
        if len(name_parts) >= 2:
            first_name = name_parts[0]
            last_name = name_parts[1]
        else:
            first_name = full_name
            last_name = "User"

        uid = f"user{user['id']}"
        dn = f"uid={uid},ou=People,dc=bionicpro,dc=corp"
        entry = (
            f"dn: {dn}\n"
            f"objectClass: inetOrgPerson\n"
            f"objectClass: organizationalPerson\n"
            f"objectClass: person\n"
            f"objectClass: top\n"
            f"cn: {full_name}\n"
            f"sn: {last_name}\n"
            f"givenName: {first_name}\n"
            f"uid: {uid}\n"
            f"mail: {user['email']}\n"
            f"userPassword: password123\n"
            "\n"
        )
        users_ldif.append(entry)
        regular_user_uids.append(dn)

        # Участие в группе по стране
        country_group = COUNTRY_TO_GROUP.get(user["country"])
        if country_group:
            country_uids[country_group].append(dn)

        # Участие в prothetic_user — если у пользователя есть протезы
        if user["prosthesis_types"]:
            prothetic_uids.append(dn)

    # Добавим специальных пользователей (из примера)
    def write_special_user(
        uid: str, cn: str, sn: str, givenName: str, mail: str, password: str
    ):
        dn = f"uid={uid},ou=People,dc=bionicpro,dc=corp"
        entry = (
            f"dn: {dn}\n"
            f"objectClass: inetOrgPerson\n"
            f"objectClass: organizationalPerson\n"
            f"objectClass: person\n"
            f"objectClass: top\n"
            f"cn: {cn}\n"
            f"sn: {sn}\n"
            f"givenName: {givenName}\n"
            f"uid: {uid}\n"
            f"mail: {mail}\n"
            f"userPassword: {password}\n"
            "\n"
        )
        return entry, dn

    # Admin
    admin_entry, admin_dn = write_special_user(
        "admin1", "Admin One", "One", "Admin", "admin1@bionicpro.com", "admin123"
    )
    users_ldif.append(admin_entry)
    regular_user_uids.append(admin_dn)

    # Prothetic specialist
    proto_entry, proto_dn = write_special_user(
        "prothetic1",
        "Prothetic One",
        "One",
        "Prothetic",
        "prothetic1@bionicpro.com",
        "prothetic123",
    )
    users_ldif.append(proto_entry)
    regular_user_uids.append(proto_dn)

    # Записываем всех пользователей
    f.writelines(users_ldif)

    # === Группы ===
    # Группа: user (все пользователи)
    f.write(f"dn: cn=user,ou=Roles,dc=bionicpro,dc=corp\n")
    f.write(f"objectClass: top\n")
    f.write(f"objectClass: groupOfNames\n")
    f.write(f"cn: user\n")
    for dn in regular_user_uids:
        f.write(f"member: {dn}\n")
    f.write("\n")

    # Группа: administrator
    f.write(f"dn: cn=administrator,ou=Roles,dc=bionicpro,dc=corp\n")
    f.write(f"objectClass: top\n")
    f.write(f"objectClass: groupOfNames\n")
    f.write(f"cn: administrator\n")
    f.write(f"member: {admin_dn}\n")
    f.write("\n")

    # Группа: prothetic_user
    f.write(f"dn: cn=prothetic_user,ou=Roles,dc=bionicpro,dc=corp\n")
    f.write(f"objectClass: top\n")
    f.write(f"objectClass: groupOfNames\n")
    f.write(f"cn: prothetic_user\n")
    for dn in prothetic_uids:
        f.write(f"member: {dn}\n")
    f.write(f"member: {proto_dn}\n")  # prothetic1 тоже входит
    f.write("\n")

    # Группы по странам
    for country_code, group_name in COUNTRY_TO_GROUP.items():
        if country_uids[group_name]:
            f.write(f"dn: cn={group_name},ou=Roles,dc=bionicpro,dc=corp\n")
            f.write(f"objectClass: top\n")
            f.write(f"objectClass: groupOfNames\n")
            f.write(f"cn: {group_name}\n")
            for dn in country_uids[group_name]:
                f.write(f"member: {dn}\n")
            f.write("\n")

print(f"✅ Сгенерировано {len(users)} + 2 спец.пользователя в config.ldif")
