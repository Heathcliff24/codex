/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   types.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: sde-cris <sde-cris@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/14 14:13:23 by sde-cris          #+#    #+#             */
/*   Updated: 2026/09/14 14:13:24 by sde-cris         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef TYPES_H
# define TYPES_H

# include <pthread.h>
# include <time.h>

typedef struct s_queue
{
	pthread_t		thread;
	struct s_queue	*next;
}	t_queue;

typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	int				busy;
	pthread_cond_t	cond;
	t_queue			*queue;
}	t_dongle;

typedef struct s_param
{
	int				coders_nb;
	int				burnout_t;
	int				compile_t;
	int				debug_t;
	int				refac_t;
	int				compile_nb;
	int				cooldown_t;
	char			*scheduler;
	struct timespec	start;
}	t_param;

typedef struct s_coder
{
	pthread_t		thread;
	int				id;
	int				nb_compiles;
	t_dongle		*dongle_l;
	t_dongle		*dongle_r;
	pthread_mutex_t *io_lock;
	t_param			*param;
}	t_coder;


#endif