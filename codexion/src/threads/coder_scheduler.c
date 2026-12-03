/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_scheduler.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 16:47:45 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 18:11:24 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

t_coder	*next_waiting_coder(t_codex *cdx)
{
	t_coder	*best;
	t_coder	*candidate;
	int		i;

	best = NULL;
	i = 0;
	while (i < cdx->config.nb_coders)
	{
		candidate = &cdx->coders[i];
		if (candidate->state == WAITING)
		{
			if (best == NULL || (!cdx->config.edf
					&& candidate->request_sequence < best->request_sequence)
				|| (cdx->config.edf
					&& (candidate->tm_lst_compile < best->tm_lst_compile
						|| (candidate->tm_lst_compile
							== best->tm_lst_compile
							&& candidate->request_sequence
							< best->request_sequence))))
				best = candidate;
		}
		i++;
	}
	return (best);
}

int	dongles_ready(t_coder *coder, int64_t elapsed)
{
	if (coder->left_dongle == coder->right_dongle)
		return (0);
	if (coder->left_dongle->in_use || coder->right_dongle->in_use)
		return (0);
	return (coder->left_dongle->available_at_ms <= elapsed
		&& coder->right_dongle->available_at_ms <= elapsed);
}
