FROM silkeh/clang:21-trixie AS builder

WORKDIR /app

COPY main.cpp ./

RUN clang++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o main

FROM debian:trixie-slim

WORKDIR /app

COPY img1.png img2.png ./
COPY --from=builder /app/main ./main

EXPOSE 8000

CMD ["/app/main"]
