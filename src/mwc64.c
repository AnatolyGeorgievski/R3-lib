#include <stdint.h>
#include <math.h>
#define MWC_A0 0xfffeb81bULL
uint64_t mwc64_next( uint64_t* state)
{
	uint64_t x = *state;
	*state = MWC_A0*(uint32_t)(x) + (x>>32);
    return x;
}
uint32_t mwc32_next( uint32_t* state, const uint32_t A)
{
	uint32_t x = *state;
	*state = A*(uint16_t)(x) + (x>>16);
    return x;//((x>>16) ^ (x&0xFFFFU));
}
/* преобразование чисел в формат float32 дает распределение [0,1) */
static inline float u64_float(uint64_t x) {
	return ((uint32_t)((x>>32) ^ (x&0xFFFFFFFFU)) >> 8) * 0x1.0p-24;
}
static inline float u32_float(uint64_t x) {
	return ((uint32_t)(x<<3)&0xFFFFF0U) * 0x1.0p-24;
}
static inline float uniform (uint64_t *state) {
	return u64_float(mwc64_next(state));
}
static inline float uniform32 (uint32_t *state) {
	const uint32_t A1 =0xFF94;//0xFFA0;
	mwc32_next(state, A1);
	return u32_float(mwc32_next(state, A1));
}

/* \brief Box-Muller transform
The standard Box–Muller transform generates values from the standard normal distribution 
(i.e. standard normal deviates) with mean 0 and standard deviation 1.
В данном алгоритме применил трюк (1-U) дает распределение (0,1]
 */
#define M_PI 3.14159265358979323846
float gaussian(uint64_t *state)
{
	float u1 = uniform(state);// однородное распределение [0,1)
	float u2 = uniform(state);// однородное распределение [0,1)
    return sqrt(-2.0f*log(1.0f-u1))*cos(2*M_PI*u2);// см функцию sincos() и cospi()
}
float gaussian32(uint32_t *state)
{
	float u1 = uniform32(state);// однородное распределение [0,1)
	float u2 = uniform32(state);// однородное распределение [0,1)
    return sqrt(-2.0f*log(1.0f-u1))*cos(2*M_PI*u2);// см функцию sincos() и cospi()
}
/*
$$f(x)={\frac {1}{{\sqrt {2\pi }}\sigma }}e^{-{\frac {1}{2}}\left({\frac {x-\mu }{\sigma }}\right)^{2}},$$
где параметр 
𝜇{\displaystyle \mu } — математическое ожидание (среднее значение), медиана и мода распределения, а параметр 
𝜎{\displaystyle \sigma } — среднеквадратическое отклонение, 
{\displaystyle \sigma ^{2}} — дисперсия распределения.
*/
#if defined(TEST_MWC64)

#include <stdio.h>
int main(){
	const int k = 64;
	const int N = 1u<<12;
	unsigned int hist[2*k];
	unsigned int cdf [2*k];
	for (int i=0;i<2*k;i++) hist[i] = 0;
	uint64_t s[1]={1};
	uint32_t s1[1]={1};
	const float sigma = k*0.3f;
	for (int j=0;j<N*k;j++){
		float v = gaussian32(s1);
		int i = rintf(v*sigma);// округление к ближайшему
		if (i>=-k && i<k) hist[i+k]++;
	}
	for (int i=0;i<2*k;i++){
		float x = (i-k)/sigma;
		float pdf = (N*k)/(sqrt(2*M_PI)*sigma)*expf(-0.5f*x*x);
		printf("%d\t,%d\n", hist[i], (int)pdf);
	}
	return 0;
}
#endif