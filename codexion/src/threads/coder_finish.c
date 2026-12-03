/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_finish.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 16:47:45 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 18:11:21 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

void	stop_locked(t_codex *cdx)
{
	cdx->stop_requested = true;
	pthread_cond_broadcast(&cdx->coordinator_changed);
}

static int	all_coders_done(t_codex *cdx)
{
	int	i;

	i = 0;
	while (i < cdx->config.nb_coders)
	{
		if (cdx->coders[i].compile_count < cdx->config.nb_compiles_required)
			return (0);
		i++;
	}
	return (1);
}

static void	release_dongles(t_coder *coder, int64_t elapsed)
{
	t_codex	*cdx;

	cdx = coder->cdx;
	coder->left_dongle->in_use = false;
	coder->right_dongle->in_use = false;
	if (elapsed >= 0)
	{
		coder->left_dongle->available_at_ms = elapsed
			+ cdx->config.dongle_cooldown;
		coder->right_dongle->available_at_ms = elapsed
			+ cdx->config.dongle_cooldown;
	}
}

static void	record_compile(t_coder *coder)
{
	t_codex	*cdx;

	cdx = coder->cdx;
	coder->compile_count++;
	if (coder->compile_count >= cdx->config.nb_compiles_required)
		coder->state = DONE;
	else
	{
		coder->state = DEBUGGING;
		log_event_locked(cdx, coder->id, "is debugging");
	}
	if (all_coders_done(cdx))
		stop_locked(cdx);
}

int	finish_compile(t_coder *coder, int compile_finished)
{
	t_codex	*cdx;
	int64_t	elapsed;
	int		result;

	cdx = coder->cdx;
	result = pthread_mutex_lock(&cdx->coordinator_mutex);
	if (result != 0)
	{
		fprintf(stderr, "coder %d: failed to lock coordinator\n", coder->id);
		return (0);
	}
	elapsed = get_time_elapsed_ms(cdx);
	release_dongles(coder, elapsed);
	if (elapsed < 0 || compile_finished < 0)
		stop_locked(cdx);
	if (compile_finished > 0 && !cdx->stop_requested)
		record_compile(coder);
	pthread_cond_broadcast(&cdx->coordinator_changed);
	result = !cdx->stop_requested && compile_finished > 0
		&& coder->state == DEBUGGING;
	pthread_mutex_unlock(&cdx->coordinator_mutex);
	return (result);
}
