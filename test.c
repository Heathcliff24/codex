#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct s_coder
{
	pthread_t thread;
	int id;
	pthread_mutex_t dongle_l;
	pthread_mutex_t dongle_r;
	int compiles;
}	t_coder ;

// void *printTime(void *start)
// {
// 	struct timespec current;
// 	struct timespec start_s = *(struct timespec *)start;
// 	clock_gettime(CLOCK_REALTIME, &current);
// 	long diff = (current.tv_sec - start_s.tv_sec) * 1000;
// 	diff += (current.tv_nsec - start_s.tv_nsec) / 1000000;
// 	printf("current : %ld\tdiff : %ld\n", current.tv_sec, diff);
// 	pthread_exit(NULL);
// 	return NULL;
// }

void *code(void *coder)
{
	t_coder *self = (t_coder *)coder;
	printf("created coder nr %d\n", self->id);
	return NULL;
}

t_coder *init_coders(int n_coders)
{
	int *ids = malloc(sizeof(int) * n_coders);
	pthread_mutex_t *dongles = malloc(sizeof(pthread_mutex_t) * (n_coders));
	t_coder *coders = malloc(sizeof(t_coder) * n_coders);
	int i = 0;
	while (i < n_coders)
	{
		coders[i].id = i + 1;
		coders[i].dongle_l = dongles[i];
		coders[i].dongle_r = dongles[(i + 1) % (n_coders - 1)];
		coders[i].compiles = 0;
		pthread_create(&coders[i].thread, NULL, code, &coders[i]);
		pthread_mutex_init(&dongles[i++], NULL);
	}
	return coders;
}

int main(int argc, char **argv)
{
	if (argc < 9 ||argc > 9)
	{
		fprintf(stderr, "number of arguments invalid");
		return 0;
	}
	int n_coders = atoi(argv[1]);
	// struct timespec start;
	// clock_gettime(CLOCK_REALTIME, &start);
	t_coder *coders = init_coders(n_coders);
	int i = 0;
	while (i < n_coders)
	{
		pthread_join(coders[i++].thread, NULL);
	}
}
