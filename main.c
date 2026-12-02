/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sde-cris <sde-cris@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/14 14:13:08 by sde-cris          #+#    #+#             */
/*   Updated: 2026/09/14 14:13:09 by sde-cris         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "types.h"

int	validate_args(int argc, char *argv[])
{
	if (argc < 9 || argc > 9)
	{
		fprintf(stderr, "Number of arguments invalid");
		return (1);
	}
	if (atoi(argv[1]) < 2)
	{
		fprintf(stderr, "Invalid number of coders (min 2)");
		return (2);
	}
	if (atoi(argv[2]) < 0
		|| atoi(argv[3]) < 0
		|| atoi(argv[4]) < 0
		|| atoi(argv[5]) < 0
		|| atoi(argv[7]) < 0)
	{
		fprintf(stderr, "Time values have to be positive integers");
		return (3);
	}
	if (strcmp(argv[8], "edf") && strcmp(argv[8], "fifo"))
	{
		fprintf(stderr, "Scheduler invalid, either \"edf\" or \"fifo\"");
		return (4);
	}
	return (0);
}

void sec_print(pthread_mutex_t *mutex, const char *msg, ...)
{
	va_list args;

	va_start(args, msg);
	pthread_mutex_lock(mutex);
	vprintf(msg, args);
	pthread_mutex_unlock(mutex);
	va_end(args);
}

void	queue_coder(char *scheduler, t_coder *coder, t_dongle *dongle)
{
	t_queue *temp;
	t_queue	*new;

	new = malloc(sizeof(t_queue));
	temp = dongle->queue;
	new->next = NULL;
	new->thread = coder->thread;
	if (dongle->queue == NULL)
	{
		dongle->queue = new;
		return;
	}
	while (temp->next != NULL)
		temp = temp->next;
	temp->next = new;
}

void	free_dongle(t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->busy = 0;
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

void	get_dongle(t_dongle *dongle, t_coder *coder, char *scheduler)
{
	t_queue *old;
	
	pthread_mutex_lock(&dongle->mutex);
	queue_coder(scheduler, coder, dongle);
	while (dongle->busy || dongle->queue->thread != coder->thread)
		pthread_cond_wait(&dongle->cond, &dongle->mutex);
	sec_print(coder->io_lock, "coder nr.%d has taken dongle %p\n", coder->id, dongle);
	old = dongle->queue;
	dongle->queue = dongle->queue->next;
	free(old);
	dongle->busy = 1;
	pthread_mutex_unlock(&dongle->mutex);
}

void	*code(void *coder)
{
	t_coder	*coder_s;

	coder_s = (t_coder *)coder;
	while (coder_s->nb_compiles > 0)
	{
		get_dongle(coder_s->dongle_l, coder_s, "fifo");
		get_dongle(coder_s->dongle_r, coder_s, "fifo");
		sec_print(coder_s->io_lock, "coder nr.%d is compiling\n", coder_s->id);
		usleep(4000000);
 		free_dongle(coder_s->dongle_r);
		free_dongle(coder_s->dongle_l);
		coder_s->nb_compiles--;
	}
	sec_print(coder_s->io_lock, "coder nr.%d has finished all compiling\n", coder_s->id);
	return (NULL);
}

void	init_dongles(int nb_coders, t_dongle *dongles)
{
	int	i;

	i = 0;
	while (i < nb_coders)
	{
		dongles[i].queue = NULL;
		dongles[i].busy = 0;
		pthread_cond_init(&dongles[i].cond, NULL);
		pthread_mutex_init(&dongles[i++].mutex, NULL);
	}
}

void	init_coders(t_param *param, t_coder *coders, 
	t_dongle *dongles, pthread_mutex_t *io_lock)
{
	int	i;

	init_dongles(param->coders_nb, dongles);
	i = 0;
	while (i < param->coders_nb)
	{
		if (i == 0)
		{
			coders[i].dongle_r = &dongles[i];
			coders[i].dongle_l = &dongles[(i + 1) % param->coders_nb];
		}
		else
		{
			coders[i].dongle_l = &dongles[i];
			coders[i].dongle_r = &dongles[(i + 1) % param->coders_nb];
		}
		coders[i].id = i + 1;
		coders[i].nb_compiles = param->compile_nb;
		coders[i].io_lock = io_lock;
		coders[i].param = param;
		pthread_create(&coders[i].thread, NULL, code, &coders[i]);
		i++;
	}
}

long	elapsed_ms(struct timespec *start)
{
	struct timespec	now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	return ((now.tv_sec - start->tv_sec) * 1000
		+ (now.tv_nsec - start->tv_nsec) / 1000000);
}

void	set_param(char *argv[], t_param *param)
{
	param->coders_nb = atoi(argv[1]);
	param->burnout_t = atoi(argv[2]);
	param->compile_t = atoi(argv[3]);
	param->debug_t = atoi(argv[4]);
	param->refac_t = atoi(argv[5]);
	param->compile_nb = atoi(argv[6]);
	param->cooldown_t = atoi(argv[7]);
	param->scheduler = argv[8];
}

int	main(int argc, char *argv[])
{
	int				i;
	t_coder			*coders;
	t_dongle		*dongles;
	t_param			param;
	pthread_mutex_t	io_lock;

	if (validate_args(argc, argv))
		return (1);
	set_param(argv, &param);
	coders = malloc(sizeof(t_coder) * param.coders_nb);
	dongles = malloc(sizeof(t_dongle) * param.coders_nb);
	pthread_mutex_init(&io_lock, NULL);
	clock_gettime(CLOCK_MONOTONIC, &param.start);
	init_coders(&param, coders, dongles, &io_lock);
	i = 0;
	while (i < atoi(argv[1]))
		pthread_join(coders[i++].thread, NULL);
	free(coders);
	free(dongles);
}
