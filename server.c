#include "net.h"

#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static void play(int fd, const char *ip)
{
    int secret = 1 + rand() % MAX_GUESS;
    int attempts = 0;
    unsigned char guess;

    printf("%s:Начало игры. Диапазон от 1 до %d\n", ip, MAX_GUESS);

    while (recv(fd, &guess, 1, 0) == 1) {
        unsigned char reply;

        if (guess < 1 || guess > MAX_GUESS) {
            reply = INVALID;
            printf("%s:Недопустимая попытка %u\n", ip, (unsigned)guess);
        } else {
            ++attempts;
            if (guess == secret) {
                reply = CORRECT;
                printf("%s:Попытка %d: %u. Угадано\n",
                       ip, attempts, (unsigned)guess);
            } else {
                reply = guess < secret ? HIGHER : LOWER;
                printf("%s:Попытка %d: %u. Загаданное число %s\n",
                       ip, attempts, (unsigned)guess,
                       reply == HIGHER ? "больше" : "меньше");
            }
        }

        if (send(fd, &reply, 1, MSG_NOSIGNAL) != 1) {
            printf("%s:Не удалось отправить ответ\n", ip);
            break;
        }
        if (reply == CORRECT)
            break;
    }
}

int main(int argc, char **argv)
{
    int port = argc == 2 ? parse_port(argv[1]) : 0;
    if (port == 0) {
        fputs("Запуск: ./server ПОРТ (от 1 до 65535)\n", stderr);
        return 1;
    }

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == -1) {
        fputs("Не удалось создать сокет сервера.\n", stderr);
        return 1;
    }

    int reuse = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons((unsigned short)port),
        .sin_addr.s_addr = htonl(INADDR_ANY)
    };

    if (bind(listener, (struct sockaddr *)&address, sizeof address) == -1 ||
        listen(listener, 8) == -1) {
        fprintf(stderr, "Не удалось запустить сервер на порту %d. Код ошибки: %d\n",
                port, errno);
        close(listener);
        return 1;
    }

    srand((unsigned)time(NULL));
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("Сервер слушает порт %d (TCP)\n", port);

    for (;;) {
        struct sockaddr_in client;
        socklen_t size = sizeof client;
        int fd = accept(listener, (struct sockaddr *)&client, &size);
        if (fd == -1) {
            if (errno == EINTR)
                continue;
            fputs("Не удалось принять подключение.\n", stderr);
            break;
        }

        char ip[INET_ADDRSTRLEN];
        if (inet_ntop(AF_INET, &client.sin_addr, ip, sizeof ip) != NULL) {
            printf("%s:Клиент подключился\n", ip);
            play(fd, ip);
            close(fd);
            printf("%s:Клиент отключился\n", ip);
        } else {
            fputs("Не удалось определить адрес клиента.\n", stderr);
            close(fd);
        }
    }

    close(listener);
    return 1;
}
