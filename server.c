/* Задание 1. Эхо-сервер: отдельный поток на каждого клиента */
#include <arpa/inet.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 5000

static int active = 0;                       /* число активных клиентов */
static pthread_mutex_t stats_m = PTHREAD_MUTEX_INITIALIZER;

struct client {
    int fd;
    struct sockaddr_in addr;
};

static int change_active(int delta)
{
    pthread_mutex_lock(&stats_m);
    active += delta;
    int now = active;
    pthread_mutex_unlock(&stats_m);
    return now;                              /* printf уже вне мьютекса */
}

static int send_all(int fd, const char *buf, size_t len)
{
    while (len > 0) {
        ssize_t n = send(fd, buf, len, 0);
        if (n == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        buf += n;
        len -= (size_t)n;
    }
    return 0;
}

static void *worker(void *arg)
{
    struct client *c = arg;                  /* поток владеет структурой */
    int port = ntohs(c->addr.sin_port);
    char buf[1024];

    printf("[+] клиент :%d, активных: %d\n", port, change_active(1));

    for (;;) {
        ssize_t n = recv(c->fd, buf, sizeof buf, 0);
        if (n == -1 && errno == EINTR) continue;
        if (n <= 0) break;                   /* клиент отключился или ошибка */
        if (send_all(c->fd, buf, (size_t)n) == -1) break;
    }

    printf("[-] клиент :%d, активных: %d\n", port, change_active(-1));
    close(c->fd);
    free(c);
    return NULL;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);                /* send в закрытый сокет не убьёт процесс */

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == -1) { perror("socket"); return 1; }

    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(PORT);

    if (bind(srv, (struct sockaddr *)&addr, sizeof addr) == -1) { perror("bind"); return 1; }
    if (listen(srv, 16) == -1) { perror("listen"); return 1; }
    printf("Сервер слушает 127.0.0.1:%d\n", PORT);

    for (;;) {
        struct sockaddr_in peer;
        socklen_t len = sizeof peer;
        int cl = accept(srv, (struct sockaddr *)&peer, &len);
        if (cl == -1) {
            if (errno == EINTR) continue;
            perror("accept");
            break;
        }

        struct client *c = malloc(sizeof *c);
        if (c == NULL) { close(cl); continue; }
        c->fd = cl;
        c->addr = peer;

        pthread_t tid;
        int err = pthread_create(&tid, NULL, worker, c);
        if (err != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            close(cl);
            free(c);
            continue;
        }
        pthread_detach(tid);
    }
    close(srv);
    return 1;
}
