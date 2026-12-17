#include "net.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int play(int fd)
{
    int low = 1;
    int high = MAX_GUESS;
    printf("Угадываю число от %d до %d.\n", low, high);

    for (int attempt = 1; low <= high; ++attempt) {
        unsigned char guess = (unsigned char)((low + high) / 2);
        unsigned char reply;
        printf("Попытка %d: %u\n", attempt, (unsigned)guess);

        if (send(fd, &guess, 1, MSG_NOSIGNAL) != 1 ||
            recv(fd, &reply, 1, 0) != 1) {
            fputs("Связь с сервером прервалась.\n", stderr);
            return 1;
        }

        switch (reply) {
        case CORRECT:
            printf("Угадано число %u. Попыток: %d\n", (unsigned)guess, attempt);
            return 0;
        case HIGHER:
            puts("Загаданное число больше.");
            low = guess + 1;
            break;
        case LOWER:
            puts("Загаданное число меньше.");
            high = guess - 1;
            break;
        default:
            fputs("Сервер отклонил попытку или прислал неизвестный ответ.\n", stderr);
            return 1;
        }
    }

    fputs("Подсказки сервера противоречат друг другу.\n", stderr);
    return 1;
}

int main(int argc, char **argv)
{
    char ip[INET_ADDRSTRLEN] = {0};
    struct sockaddr_in address = {.sin_family = AF_INET};

    if (argc != 2) {
        fputs("Запуск: ./client IPv4:ПОРТ\n", stderr);
        return 1;
    }

    const char *colon = strchr(argv[1], ':');
    if (colon == NULL || (size_t)(colon - argv[1]) >= sizeof ip) {
        fputs("Укажи адрес в формате IPv4:ПОРТ.\n", stderr);
        return 1;
    }

    memcpy(ip, argv[1], (size_t)(colon - argv[1]));
    int port = parse_port(colon + 1);
    if (port == 0 || inet_pton(AF_INET, ip, &address.sin_addr) != 1) {
        fputs("Неверный IPv4-адрес или порт.\n", stderr);
        return 1;
    }

    address.sin_port = htons((unsigned short)port);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        fputs("Не удалось создать сокет клиента.\n", stderr);
        return 1;
    }
    if (connect(fd, (struct sockaddr *)&address, sizeof address) == -1) {
        fprintf(stderr, "Не удалось подключиться к %s.\n", argv[1]);
        close(fd);
        return 1;
    }

    int result = play(fd);
    close(fd);
    return result;
}
