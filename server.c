#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "monitor.h"

#define PUERTO   6666
#define BACKLOG  10
#define BUFSIZE  256

static void manejador_sigchld(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0) { }
}

static void ignorar_sigint(int sig) {
    (void)sig;
}

static void configurar_senales(void) {
    struct sigaction sa_chld;
    memset(&sa_chld, 0, sizeof(sa_chld));
    sa_chld.sa_handler = manejador_sigchld;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa_chld, NULL) == -1) {
        perror("sigaction SIGCHLD");
        exit(EXIT_FAILURE);
    }

    struct sigaction sa_int;
    memset(&sa_int, 0, sizeof(sa_int));
    sa_int.sa_handler = ignorar_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    if (sigaction(SIGINT, &sa_int, NULL) == -1) {
        perror("sigaction SIGINT");
        exit(EXIT_FAILURE);
    }
}

static int crear_socket_servidor(void) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); exit(EXIT_FAILURE); }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(PUERTO);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(fd); exit(EXIT_FAILURE);
    }
    if (listen(fd, BACKLOG) < 0) {
        perror("listen"); close(fd); exit(EXIT_FAILURE);
    }
    return fd;
}

static void atender_cliente(int cliente_fd, int pipe_escritura,
                            const char *ip_cliente) {
	ssize_t n_write = write(pipe_escritura, ip_cliente, strlen(ip_cliente) + 1);
	if (n_write < 0) { /* ignorar error, cerramos igual */ }
    	close(pipe_escritura);

    char buf[BUFSIZE] = {0};
    ssize_t n = read(cliente_fd, buf, BUFSIZE - 1);
    if (n <= 0) { close(cliente_fd); exit(0); }

    buf[strcspn(buf, "\r\n")] = '\0';

    char respuesta[BUFSIZE];
    int len = formatear_respuesta(buf, respuesta, sizeof(respuesta));

	ssize_t n_send = write(cliente_fd, respuesta, len);
	if (n_send < 0) { /* ignorar, solo cerramos */ }
    close(cliente_fd);
    exit(0);
}

static void test_run(void) {
    configurar_senales();
    int fd = crear_socket_servidor();
    printf("[TEST] Servidor inicializado en puerto %d\n", PUERTO);
    printf("[TEST] Total de episodios en BD: %d\n", total_episodios());

    const Episodio *ep = buscar_episodio("S01E01");
    if (!ep) { fprintf(stderr, "[TEST] ERROR: BD no responde\n"); exit(1); }
    printf("[TEST] BD OK: %s - %.1f\n", ep->titulo, ep->puntuacion);

    close(fd);
    printf("[TEST] Socket cerrado. Test exitoso.\n");
    exit(0);
}

int main(int argc, char *argv[]) {
    if (argc == 2 && strcmp(argv[1], "--test-run") == 0) {
        test_run();
    }

    configurar_senales();
    int servidor_fd = crear_socket_servidor();
    printf("Servidor escuchando en puerto %d (PID %d)\n", PUERTO, getpid());

    int tuberia[2];

    while (1) {
        if (pipe(tuberia) < 0) { perror("pipe"); continue; }

        struct sockaddr_in cliente_addr;
        socklen_t addr_len = sizeof(cliente_addr);
        int cliente_fd = accept(servidor_fd,
                                (struct sockaddr*)&cliente_addr, &addr_len);
        if (cliente_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            close(tuberia[0]); close(tuberia[1]);
            continue;
        }

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &cliente_addr.sin_addr, ip, sizeof(ip));

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            close(cliente_fd);
            close(tuberia[0]); close(tuberia[1]);
            continue;
        }

        if (pid == 0) {
            close(servidor_fd);
            close(tuberia[0]);
            atender_cliente(cliente_fd, tuberia[1], ip);
        } else {
            close(cliente_fd);
            close(tuberia[1]);

            char ip_recibida[INET_ADDRSTRLEN] = {0};
            ssize_t n_read = read(tuberia[0], ip_recibida, sizeof(ip_recibida) - 1);
		if (n_read < 0) { ip_recibida[0] = '\0'; }
            close(tuberia[0]);

            printf("Conexión de %s atendida por PID %d\n", ip_recibida, pid);
            fflush(stdout);
        }
    }
    return 0;
}
