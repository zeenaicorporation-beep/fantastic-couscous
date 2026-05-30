FROM python:3.11-slim

WORKDIR /app

# Instala dependências do sistema
RUN apt-get update && apt-get install -y --no-install-recommends \
    git \
    curl \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# Copia requirements e instala dependências Python
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

# Copia código da aplicação
COPY main.py .

# Configura variáveis de ambiente
ENV PORT=8080
ENV PYTHONUNBUFFERED=1
ENV LOG_LEVEL=info

# Expõe a porta
EXPOSE 8080

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD curl -f http://localhost:${PORT}/health || exit 1

# Comando de inicialização
CMD exec uvicorn main:app --host 0.0.0.0 --port ${PORT} --workers 4 --log-level ${LOG_LEVEL}
