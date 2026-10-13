#include <stdint.h>
#include <stdlib.h>
#ifndef RAND_MAX
#define RAND_MAX (~0)
#endif

#define MWC_A0 0xfffeb81bULL
static uint64_t __rand_state = ~0x5EED064FUL;

void srand(unsigned int seed) {
    __rand_state = (seed ? seed : ~0u);
}
long int random(void){
    uint64_t x = __rand_state;
    x = MWC_A0 * (uint32_t)(x) + (x >> 32);
    __rand_state = x;
	return (x ^ x>>32) & RAND_MAX;
}
char *setstate(char *state) {
    __builtin_memcpy(&__rand_state, state, sizeof(__rand_state));
    return NULL;
}

int rand(void) {
    return random();
}
char *initstate(unsigned int seed, char *state, size_t n){
    __builtin_memcpy(&__rand_state, state, sizeof(__rand_state));
    // srand(seed); -- поправить
    return (char*)&__rand_state;
}