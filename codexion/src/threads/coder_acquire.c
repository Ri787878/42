/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_acquire.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 16:47:45 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 16:47:45 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

#include <errno.h>

static int	wait_for_cooldown(t_coder *coder, int64_t elapsed)
{
	t_codex			*cdx;
	struct timespec	deadline;
	int64_t			ready_at;
	long			wait_ms;

	cdx = coder->cdx;
	ready_at = coder->left_dongle->available_at_ms;
	if (coder->right_dongle->available_at_ms > ready_at)
		ready_at = coder->right_dongle->available_at_ms;
	wait_ms = (long)(ready_at - elapsed);
	if (wait_ms < 1)
		wait_ms = 1;
	if (get_realtime_deadline_ms(&deadline, wait_ms) != 0)
	{
		fprintf(stderr, "coder %d: failed to get wait deadline\n", coder->id);
		stop_locked(cdx);
		return (-1);
	}
	return (pthread_cond_timedwait(&cdx->coordinator_changed,
			&cdx->coordinator_mutex, &deadline));
}

static int	wait_for_change(t_coder *coder, int64_t elapsed)
{
	t_codex	*cdx;
	int		result;

	cdx = coder->cdx;
	if (next_waiting_coder(cdx) == coder
		&& coder->left_dongle != coder->right_dongle
		&& !coder->left_dongle->in_use && !coder->right_dongle->in_use)
		result = wait_for_cooldown(coder, elapsed);
	else
		result = pthread_cond_wait(&cdx->coordinator_changed,
				&cdx->coordinator_mutex);
	if (result == -1)
		return (0);
	if (result != 0 && result != ETIMEDOUT)
	{
		fprintf(stderr, "coder %d: failed while waiting for dongles\n",
			coder->id);
		stop_locked(cdx);
		return (0);
	}
	return (1);
}

static void	take_dongles(t_coder *coder, int64_t elapsed)
{
	t_codex	*cdx;

	cdx = coder->cdx;
	coder->left_dongle->in_use = true;
	coder->right_dongle->in_use = true;
	coder->tm_lst_compile = elapsed;
	coder->state = COMPILING;
	log_event_locked(cdx, coder->id, "has taken a dongle");
	log_event_locked(cdx, coder->id, "has taken a dongle");
	log_event_locked(cdx, coder->id, "is compiling");
}

static int	wait_for_dongles(t_coder *coder)
{
	t_codex	*cdx;
	int64_t	elapsed;

	cdx = coder->cdx;
	while (!cdx->stop_requested)
	{
		elapsed = get_time_elapsed_ms(cdx);
		if (elapsed < 0)
		{
			fprintf(stderr, "coder %d: failed to read elapsed time\n",
				coder->id);
			stop_locked(cdx);
			break ;
		}
		if (next_waiting_coder(cdx) == coder && dongles_ready(coder, elapsed))
		{
			take_dongles(coder, elapsed);
			return (1);
		}
		if (!wait_for_change(coder, elapsed))
			break ;
	}
	return (0);
}

int	acquire_dongles(t_coder *coder)
{
	t_codex	*cdx;
	int		result;

	cdx = coder->cdx;
	result = pthread_mutex_lock(&cdx->coordinator_mutex);
	if (result != 0)
	{
		fprintf(stderr, "coder %d: failed to lock coordinator\n", coder->id);
		return (0);
	}
	coder->request_sequence = ++cdx->next_request_sequence;
	coder->state = WAITING;
	result = wait_for_dongles(coder);
	pthread_mutex_unlock(&cdx->coordinator_mutex);
	return (result);
}
