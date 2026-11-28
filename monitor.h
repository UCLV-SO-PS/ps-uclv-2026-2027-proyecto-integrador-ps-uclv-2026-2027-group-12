#ifndef MONITOR_H
#define MONITOR_H

#define CODIGO_LEN 7

typedef struct {
    char codigo[CODIGO_LEN];
    char titulo[64];
    float puntuacion;
    int   votos;
} Episodio;

int total_episodios(void);
const Episodio* buscar_episodio(const char *codigo);
int formatear_respuesta(const char *codigo, char *buffer, int tam_buffer);

#endif
