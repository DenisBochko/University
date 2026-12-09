собрать docker image:
docker build -t httpcppserver:latest .

запустить контейнер:
docker run -d --rm --name httpcppserver -p 127.0.0.1:8000:8000 httpcppserver:latest

остановить:
docker stop httpcppserver
