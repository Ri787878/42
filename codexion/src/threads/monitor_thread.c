/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor_thread.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 09:58:54 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 16:31:35 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

#include <errno.h>

static void	stop_monitor(t_codex *cdx, const char *message)
{
	if (message != NULL)
		fprintf(stderr, "monitor: %s\n", message);
	cdx->stop_requested = true;
	pthread_cond_broadcast(&cdx->coordinator_changed);
}

static t_coder	*find_burned_out_coder(t_codex *cdx, int64_t elapsed)
{
	int	i;

	i = 0;
	while (i < cdx->config.nb_coders)
	{
		if (cdx->coders[i].state != DONE
			&& elapsed - cdx->coders[i].tm_lst_compile
			>= cdx->config.tm_burnout)
			return (&cdx->coders[i]);
		i++;
	}
	return (NULL);
}

static int	wait_for_change(t_codex *cdx)
{
	struct timespec	deadline;
	int				result;

	if (get_realtime_deadline_ms(&deadline, 1) != 0)
	{
		stop_monitor(cdx, "failed to get wait deadline");
		return (0);
	}
	result = pthread_cond_timedwait(&cdx->coordinator_changed,
			&cdx->coordinator_mutex, &deadline);
	if (result != 0 && result != ETIMEDOUT)
	{
		stop_monitor(cdx, "failed to wait on coordinator");
		return (0);
	}
	return (1);
}

static void	monitor_loop(t_codex *cdx)
{
	int64_t	elapsed;
	t_coder	*burned_out;

	while (!cdx->stop_requested)
	{
		elapsed = get_time_elapsed_ms(cdx);
		if (elapsed < 0)
		{
			stop_monitor(cdx, "failed to read elapsed time");
			break ;
		}
		burned_out = find_burned_out_coder(cdx, elapsed);
		if (burned_out != NULL)
		{
			log_event_locked(cdx, burned_out->id, "burned out");
			stop_monitor(cdx, NULL);
			break ;
		}
		if (!wait_for_change(cdx))
			break ;
	}
}

void	*mont_thr_fn(void *arg)
{
	t_codex	*cdx;
	int		result;

	cdx = (t_codex *)arg;
	result = pthread_mutex_lock(&cdx->coordinator_mutex);
	if (result != 0)
	{
		fprintf(stderr, "monitor: failed to lock coordinator\n");
		return (NULL);
	}
	monitor_loop(cdx);
	pthread_mutex_unlock(&cdx->coordinator_mutex);
	return (NULL);
}
