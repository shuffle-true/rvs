FROM python:3.12-slim

ENV PYTHONUNBUFFERED=1 PYTHONDONTWRITEBYTECODE=1 PIP_NO_CACHE_DIR=1
WORKDIR /app

COPY requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt

COPY --chown=10001:10001 app.py web.py ./
RUN useradd --system --uid 10001 --no-create-home appuser
USER 10001:10001

EXPOSE 8080 8081
CMD ["python", "app.py"]
