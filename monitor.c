#include <stdio.h>
#include <string.h>
#include "monitor.h"

static const Episodio bd[] = {
    {"S01E01", "The Hedge Knight",           9.2f, 45120},
    {"S01E02", "Hard Salt Beef",             8.8f, 38900},
    {"S01E03", "The Squire",                 9.5f, 52400},
    {"S01E04", "Seven",                      9.1f, 41200},
    {"S01E05", "In the Name of the Mother",  9.7f, 68300},
    {"S01E06", "The Morrow",                 9.4f, 49800}
};

static const int TOTAL = sizeof(bd) / sizeof(bd[0]);

int total_episodios(void) {
    return TOTAL;
}

const Episodio* buscar_episodio(const char *codigo) {
    if (!codigo) return NULL;
    for (int i = 0; i < TOTAL; i++) {
        if (strcmp(bd[i].codigo, codigo) == 0)
            return &bd[i];
    }
    return NULL;
}

int formatear_respuesta(const char *codigo, char *buffer, int tam_buffer) {
    const Episodio *ep = buscar_episodio(codigo);
    if (!ep) {
        return snprintf(buffer, tam_buffer,
                        "ERROR: Episodio '%s' no encontrado\n", codigo);
    }
    return snprintf(buffer, tam_buffer,
                    "Código: %s\n"
                    "Título: %s\n"
                    "Puntuación IMDB: %.1f\n"
                    "Votos: %d\n",
                    ep->codigo, ep->titulo, ep->puntuacion, ep->votos);
}
