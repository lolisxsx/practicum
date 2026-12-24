CC = gcc
# -O0: чтобы компилятор не свернул цикл в одно прибавление и гонка была видна
CFLAGS = -std=gnu11 -Wall -Wextra -O0 -g -pthread

all: server race mutex

server: src/server.c
	$(CC) $(CFLAGS) $< -o $@

race: src/race.c
	$(CC) $(CFLAGS) $< -o $@

mutex: src/mutex.c
	$(CC) $(CFLAGS) $< -o $@

tsan: src/race.c src/mutex.c
	$(CC) $(CFLAGS) -fsanitize=thread src/race.c -o race_tsan
	$(CC) $(CFLAGS) -fsanitize=thread src/mutex.c -o mutex_tsan

clean:
	rm -f server race mutex race_tsan mutex_tsan

.PHONY: all tsan clean
