/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 09:59:19 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 18:11:51 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	runtime(t_codex *cdx);
static void	request_stop(t_codex *cdx);

int	codexion(t_codex *cdx)
{
	int	result;

	result = pthread_create(&cdx->monitor_thread, NULL, mont_thr_fn, cdx);
	if (result != 0)
	{
		print_to_stderr("failed to create monitor thread");
		request_stop(cdx);
		while (cdx->coder_threads_started > 0)
			pthread_join(
				cdx->coders[--cdx->coder_threads_started].thread,
				NULL);
		free_codexion_struct(cdx);
		return (-32);
	}
	runtime(cdx);
	while (cdx->coder_threads_started > 0)
		pthread_join(cdx->coders[--cdx->coder_threads_started].thread, NULL);
	pthread_join(cdx->monitor_thread, NULL);
	free_codexion_struct(cdx);
	return (1);
}

static void	runtime(t_codex *cdx)
{
	int	result;

	result = pthread_mutex_lock(&cdx->coordinator_mutex);
	if (result != 0)
	{
		fprintf(stderr, "runtime: failed to lock coordinator\n");
		return ;
	}
	while (!cdx->stop_requested)
	{
		result = pthread_cond_wait(
				&cdx->coordinator_changed,
				&cdx->coordinator_mutex);
		if (result != 0)
		{
			fprintf(stderr, "runtime: failed to wait on coordinator\n");
			cdx->stop_requested = true;
			pthread_cond_broadcast(&cdx->coordinator_changed);
			break ;
		}
	}
	pthread_mutex_unlock(&cdx->coordinator_mutex);
}

static void	request_stop(t_codex *cdx)
{
	pthread_mutex_lock(&cdx->coordinator_mutex);
	cdx->stop_requested = true;
	pthread_cond_broadcast(&cdx->coordinator_changed);
	pthread_mutex_unlock(&cdx->coordinator_mutex);
}
