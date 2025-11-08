// src/components/ReportPage.tsx

import React, { useEffect, useState } from 'react';

const ReportPage: React.FC = () => {
  const [loading, setLoading] = useState<boolean>(true);
  const [error, setError] = useState<string | null>(null);
  const [canDownload, setCanDownload] = useState<boolean>(false);
  const [currentTime, setCurrentTime] = useState<string>('');

  // Обновление времени
  useEffect(() => {
    const updateClock = () => {
      const now = new Date();
      setCurrentTime(now.toLocaleString('ru-RU'));
    };
    updateClock();
    const interval = setInterval(updateClock, 1000);
    return () => clearInterval(interval);
  }, []);

  // Проверка доступности отчёта (GET запрос без парсинга тела)
  useEffect(() => {
    const checkReport = async () => {
      try {
        const response = await fetch('http://localhost:8083/api/reports', {
          method: 'GET',
          credentials: 'include', // обязательно
        });

        if (response.status === 401) {
          setError('❌ Вы не авторизованы. Войдите в систему.');
          return;
        }

        if (response.status === 404) {
          setError('📊 Отчёт пока не доступен. Попробуйте позже.');
          return;
        }

        if (!response.ok) {
          throw new Error(`Ошибка сервера: ${response.status}`);
        }

        // Если ответ успешный — файл существует, можно предлагать скачать
        setCanDownload(true);
      } catch (err) {
        setError('⚠️ Не удалось подключиться к серверу. Проверьте интернет или сервер.');
        console.error('Ошибка при проверке отчёта:', err);
      } finally {
        setLoading(false);
      }
    };

    checkReport();
  }, []);

  // Функция скачивания отчёта
  const handleDownload = async () => {
    try {
      const response = await fetch('http://localhost:8083/api/reports', {
        method: 'GET',
        credentials: 'include',
      });

      if (response.status === 401) {
        setError('🔒 Сессия истекла. Пожалуйста, войдите снова.');
        return;
      }

      if (!response.ok) {
        throw new Error(`Ошибка загрузки: ${response.status}`);
      }

      // Чтение CSV как текст
      const csvText = await response.text();

      // Создание файла и скачивание
      const blob = new Blob([csvText], { type: 'text/csv;charset=utf-8;' });
      const url = URL.createObjectURL(blob);
      const link = document.createElement('a');
      link.href = url;
      link.setAttribute('download', `отчёт_${new Date().toISOString().split('T')[0]}.csv`);
      document.body.appendChild(link);
      link.click();
      document.body.removeChild(link);
      URL.revokeObjectURL(url);
    } catch (err) {
      setError('❌ Не удалось скачать отчёт. Попробуйте снова.');
      console.error('Ошибка при скачивании:', err);
    }
  };

  if (loading) {
    return (
      <div style={styles.centered}>
        <div style={styles.spinner}></div>
        <p style={{ color: '#4b5563', fontSize: '18px' }}>Проверка доступа к отчёту...</p>
      </div>
    );
  }

  return (
    <div style={styles.container}>
      {/* Шапка */}
      <header style={styles.header}>
        <h1 style={styles.title}>📊 Отчёт</h1>
        <div style={styles.clock}>{currentTime}</div>
      </header>

      {/* Основной блок */}
      <main style={styles.main}>
        {error ? (
          <div style={styles.errorBox}>
            <p style={styles.errorText}>{error}</p>
            {!error.includes('авторизованы') && (
              <button onClick={() => window.location.reload()} style={styles.retryButton}>
                Повторить
              </button>
            )}
            {error.includes('авторизованы') && (
              <a
                href="http://localhost:8082/auth/login"
                target="_blank"
                rel="noopener noreferrer"
                style={styles.loginLink}
              >
                Войти
              </a>
            )}
          </div>
        ) : (
          <div style={styles.successCard}>
            <h2 style={styles.successTitle}>Готово к скачиванию</h2>
            <p style={styles.successText}>
              Ваш персональный отчёт доступен для скачивания.
            </p>
            <button onClick={handleDownload} style={styles.downloadButton}>
              💾 Скачать отчёт (CSV)
            </button>
          </div>
        )}
      </main>

      {/* Подвал */}
      <footer style={styles.footer}>
        © 2025 BionicPro Reports | Защищено авторизацией
      </footer>
    </div>
  );
};

// Стили
const styles: { [key: string]: React.CSSProperties } = {
  container: {
    fontFamily: 'Segoe UI, Tahoma, Geneva, Verdana, sans-serif',
    backgroundColor: '#f9fafb',
    minHeight: '100vh',
    padding: '20px 40px',
    margin: 0,
  },
  centered: {
    display: 'flex',
    flexDirection: 'column',
    justifyContent: 'center',
    alignItems: 'center',
    minHeight: '100vh',
    backgroundColor: '#f9fafb',
  },
  spinner: {
    width: '50px',
    height: '50px',
    border: '5px solid #f3f3f3',
    borderTop: '5px solid #3b82f6',
    borderRadius: '50%',
    animation: 'spin 1s linear infinite',
    marginBottom: '20px',
  },
  header: {
    display: 'flex',
    justifyContent: 'space-between',
    alignItems: 'center',
    marginBottom: '30px',
    borderBottom: '2px solid #e2e8f0',
    paddingBottom: '15px',
  },
  title: {
    margin: 0,
    fontSize: '28px',
    color: '#1e293b',
    fontWeight: '600',
  },
  clock: {
    backgroundColor: '#e2e8f0',
    padding: '8px 16px',
    borderRadius: '8px',
    fontSize: '14px',
    color: '#475569',
  },
  main: {
    display: 'flex',
    justifyContent: 'center',
  },
  errorBox: {
    backgroundColor: '#fef2f2',
    padding: '30px',
    borderRadius: '12px',
    border: '1px solid #fecaca',
    textAlign: 'center',
    maxWidth: '500px',
    boxShadow: '0 4px 6px rgba(0, 0, 0, 0.1)',
  },
  errorText: {
    color: '#b91c1c',
    fontSize: '16px',
    lineHeight: '1.6',
    marginBottom: '16px',
  },
  retryButton: {
    padding: '10px 20px',
    backgroundColor: '#f59e0b',
    color: 'white',
    border: 'none',
    borderRadius: '6px',
    cursor: 'pointer',
    fontWeight: '500',
    marginRight: '10px',
  },
  loginLink: {
    display: 'inline-block',
    padding: '10px 20px',
    backgroundColor: '#dc2626',
    color: 'white',
    textDecoration: 'none',
    borderRadius: '6px',
    fontWeight: '500',
  },
  successCard: {
    backgroundColor: '#ffffff',
    padding: '40px',
    borderRadius: '16px',
    textAlign: 'center',
    maxWidth: '500px',
    boxShadow: '0 10px 25px rgba(0, 0, 0, 0.08)',
    border: '1px solid #e2e8f0',
  },
  successTitle: {
    margin: '0 0 12px 0',
    fontSize: '24px',
    color: '#166534',
  },
  successText: {
    color: '#475569',
    fontSize: '16px',
    marginBottom: '24px',
  },
  downloadButton: {
    padding: '14px 28px',
    backgroundColor: '#059669',
    color: 'white',
    border: 'none',
    borderRadius: '8px',
    fontSize: '16px',
    fontWeight: '600',
    cursor: 'pointer',
    display: 'flex',
    alignItems: 'center',
    gap: '8px',
    justifyContent: 'center',
    transition: 'background-color 0.3s',
  },
  footer: {
    textAlign: 'center',
    marginTop: '60px',
    color: '#94a3b8',
    fontSize: '14px',
  },
};

// Анимация спиннера
const styleSheet = document.styleSheets[0] || document.styleSheets[1]; // хак для SSR
if (styleSheet) {
  styleSheet.insertRule(
    '@keyframes spin { 0% { transform: rotate(0deg); } 100% { transform: rotate(360deg); } }',
    styleSheet.cssRules.length
  );
}

export default ReportPage;
