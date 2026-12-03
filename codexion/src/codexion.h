/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 09:59:22 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 16:31:18 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <stdlib.h>
# include <stdio.h>
# include <stdint.h>
# include <string.h>
# include <pthread.h>
# include <time.h>
# include <sys/time.h>
# include <stdbool.h>
# include <inttypes.h>

// Early declarations
typedef struct s_codexion	t_codex;

// Enum for coder state
typedef enum e_coder_state
{
	IDLE,
	COMPILING,
	WAITING,
	DEBUGGING,
	REFACTORING,
	DONE
}	t_coder_state;

// Configs Struct
typedef struct s_config
{
	int		nb_coders;
	long	tm_burnout;
	long	tm_compile;
	long	tm_debug;
	long	tm_refactor;
	long	nb_compiles_required;
	long	dongle_cooldown;
	bool	edf;
}	t_config;

// Dongle Struct
typedef struct s_dongle
{
	long int	id;
	bool		in_use;
	int64_t		available_at_ms;

}	t_dongle;

// Coder Struct
typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	t_codex			*cdx;
	t_dongle		*left_dongle;
	t_dongle		*right_dongle;
	t_coder_state	state;
	long int		tm_lst_compile;
	long int		compile_count;
	int64_t			request_sequence;

}	t_coder;

// Project struct
struct s_codexion
{
	t_config		config;
	struct timespec	start_time;
	// Threads
	pthread_t		monitor_thread;
	pthread_mutex_t	coordinator_mutex;
	pthread_cond_t	coordinator_changed;
	bool			coordinator_mutex_initialized;
	bool			coordinator_cond_initialized;
	bool			stop_requested;
	int				coder_threads_started;
	int64_t			next_request_sequence;

	t_dongle		*dongles;
	t_coder			*coders;
};

// Debug Utils
void	log_event_locked(t_codex *cdx, int coder_id,
			const char *message);

// Time Utils
int64_t	get_time_elapsed_ms(t_codex *cdx);
int		get_realtime_deadline_ms(struct timespec *deadline, long wait_ms);

// Declare Utils
t_codex	*init_codexion_struct(t_config *configs);
void	free_codexion_struct(t_codex *cdx);
int		allocate_arrays(t_codex *cdx);
int		print_to_stderr(const char *msg);

// Parcer
int		parse_arguments(char **argv, t_config *configs);

// Codexion main function
int		codexion(t_codex *cdx);

// Monitoring Threads
void	*mont_thr_fn(void *arg);

// Coder Threads
void	*coder_thr_fn(void *arg);
void	stop_locked(t_codex *cdx);
t_coder	*next_waiting_coder(t_codex *cdx);
int		dongles_ready(t_coder *coder, int64_t elapsed);
int		acquire_dongles(t_coder *coder);
int		finish_compile(t_coder *coder, int compile_finished);
int		wait_for_duration(t_codex *cdx, long duration_ms);

#endif
