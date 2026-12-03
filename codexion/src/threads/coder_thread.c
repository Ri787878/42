/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_thread.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 09:58:50 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 16:47:45 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

static int	set_coder_state(t_coder *coder, t_coder_state state)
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
	if (cdx->stop_requested)
	{
		pthread_mutex_unlock(&cdx->coordinator_mutex);
		return (0);
	}
	coder->state = state;
	if (state == REFACTORING)
		log_event_locked(cdx, coder->id, "is refactoring");
	pthread_cond_broadcast(&cdx->coordinator_changed);
	pthread_mutex_unlock(&cdx->coordinator_mutex);
	return (1);
}

static int	run_debug_refactor(t_coder *coder)
{
	t_codex	*cdx;

	cdx = coder->cdx;
	if (!wait_for_duration(cdx, cdx->config.tm_debug))
		return (0);
	if (!set_coder_state(coder, REFACTORING))
		return (0);
	if (!wait_for_duration(cdx, cdx->config.tm_refactor))
		return (0);
	return (set_coder_state(coder, IDLE));
}

void	*coder_thr_fn(void *arg)
{
	t_coder	*coder;
	int		compile_finished;

	coder = (t_coder *)arg;
	while (acquire_dongles(coder))
	{
		compile_finished = wait_for_duration(coder->cdx,
				coder->cdx->config.tm_compile);
		if (!finish_compile(coder, compile_finished))
			break ;
		if (!run_debug_refactor(coder))
			break ;
	}
	return (NULL);
}
