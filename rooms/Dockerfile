FROM python:3.12-slim
WORKDIR /app
ENV PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1
RUN --mount=type=bind,target=/deps python -m pip install --no-cache-dir $(if ls /deps/gunicorn-*.whl >/dev/null 2>&1; then echo --no-index --find-links=/deps; fi) --require-hashes -r /deps/requirements.txt
COPY --chmod=0444 service.py .
USER 10001:10001
# All threads must share one in-memory party registry.
CMD ["gunicorn","--no-control-socket","--bind","127.0.0.1:8765","--workers","1","--threads","8","--timeout","20","service:app"]
