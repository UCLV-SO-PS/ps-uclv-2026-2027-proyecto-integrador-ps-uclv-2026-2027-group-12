#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PUERTO  6666
#define SERVIDOR "127.0.0.1"
#define BUFSIZE 512

int main(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(PUERTO);
    inet_pton(AF_INET, SERVIDOR, &addr.sin_addr);

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect"); close(fd); return 1;
    }

    char linea[16];
    printf("Ingrese código de episodio (ej. S01E01): ");
    if (!fgets(linea, sizeof(linea), stdin)) { close(fd); return 1; }

	ssize_t n_write = write(fd, linea, strlen(linea));
		if (n_write < 0) { perror("write"); close(fd); return 1; }
    char buf[BUFSIZE];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';
        printf("%s", buf);
    }

    close(fd);
    return 0;
}
