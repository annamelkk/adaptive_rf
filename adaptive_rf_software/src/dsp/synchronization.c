#include "syncronization.h"

// Barker codes
static const int8_t BARKER13[13] = {1, 1, 1, 1, 1, -1, -1, 1, 1, -1, 1, -1, 1};
static const int8_t BARKER5[5] = {1, 1, 1, -1, 1};

/* 13 symbols, sidelobes 1/13 (~7.7%), ~11 dB gain */
#define BARKER13_LEN 13u

/* 65 symbols, sidelobes 13/65 (20%), ~18 dB gain (Kronecker product: A x B) */
#define BARKER65_LEN (sizeof(BARKER13) * sizeof(BARKER5))

typedef struct {
    const char *name;
    const int8_t *data;
    size_t len;
} PREAMBLE;

static int8_t barker65_storage[BARKER65_LEN];
static int barker65_initialized = 0;

static void init_barker65(void) {
    if (barker65_initialized) {
        return;
    }
    for (size_t i = 0; i < sizeof(BARKER13); ++i) {
        for (size_t j = 0; j < sizeof(BARKER5); ++j) {
            barker65_storage[i * sizeof(BARKER5) + j] =
                (int8_t)(BARKER13[i] * BARKER5[j]);
        }
    }
    barker65_initialized = 1;
}

static const PREAMBLE PREAMBLES[2] = {
    { "barker13", BARKER13,          BARKER13_LEN },
    { "barker65", barker65_storage,  BARKER65_LEN },
};

int get_preamble(const char *name, const int8_t **data, size_t *len) {
    if (strcmp(name, "barker13") == 0) {
        *data = PREAMBLES[0].data;
        *len = PREAMBLES[0].len;
        return 0;
    } else if (strcmp(name, "barker65") == 0) {
        init_barker65();
        *data = PREAMBLES[1].data;
        *len = PREAMBLES[1].len;
        return 0;
    } else {
        return -1; // unknown preamble
    }
}




double estimate_cfo(const float complex *x, size_t n, double fs, double max_cfo)
{

}


void   costas_run(const float complex *s, size_t n, const float *pre_sym, size_t npre,
                  float alpha, float beta, float complex *out)
{

}