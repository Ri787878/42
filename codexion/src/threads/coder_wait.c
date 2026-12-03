/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_wait.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 16:47:45 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 16:47:45 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

#include <errno.h>

static int	wait_once(t_codex *cdx, long remaining)
{
	struct timespec	deadline;
	int				result;

	if (get_realtime_deadline_ms(&deadline, (long)remaining) != 0)
	{
		fprintf(stderr, "coder: failed to get action deadline\n");
		stop_locked(cdx);
		return (0);
	}
	result = pthread_cond_timedwait(&cdx->coordinator_changed,
			&cdx->coordinator_mutex, &deadline);
	if (result != 0 && result != ETIMEDOUT)
	{
		fprintf(stderr, "coder: failed while waiting for action\n");
		stop_locked(cdx);
		return (0);
	}
	return (1);
}

static int	wait_for_remaining(t_codex *cdx, int64_t start,
		long duration_ms)
{
	int64_t	elapsed;
	int64_t	remaining;

	while (!cdx->stop_requested)
	{
		elapsed = get_time_elapsed_ms(cdx);
		if (elapsed < 0)
		{
			fprintf(stderr, "coder: failed to read elapsed time\n");
			stop_locked(cdx);
			break ;
		}
		remaining = duration_ms - (elapsed - start);
		if (remaining <= 0)
			return (1);
		if (!wait_once(cdx, remaining))
			break ;
	}
	return (0);
}

int	wait_for_duration(t_codex *cdx, long duration_ms)
{
	int64_t	start;
	int		result;

	result = pthread_mutex_lock(&cdx->coordinator_mutex);
	if (result != 0)
	{
		fprintf(stderr, "coder: failed to lock coordinator\n");
		return (0);
	}
	start = get_time_elapsed_ms(cdx);
	if (start < 0)
	{
		fprintf(stderr, "coder: failed to read elapsed time\n");
		stop_locked(cdx);
		pthread_mutex_unlock(&cdx->coordinator_mutex);
		return (0);
	}
	result = wait_for_remaining(cdx, start, duration_ms);
	pthread_mutex_unlock(&cdx->coordinator_mutex);
	return (result);
}
