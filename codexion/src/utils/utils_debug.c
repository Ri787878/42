/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils_debug.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 09:57:56 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 16:04:12 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../codexion.h"

void	log_event_locked(t_codex *cdx, int coder_id,
						const char *message)
{
	int64_t	elapsed;

	elapsed = get_time_elapsed_ms(cdx);
	if (elapsed < 0)
	{
		fprintf(stderr, "log: failed to read elapsed time\n");
		return ;
	}
	printf("%" PRIi64 " %d %s\n", elapsed, coder_id, message);
}

int	print_to_stderr(const char *msg)
{
	fprintf(stderr, "Error: %s\n", msg);
	return (-1);
}
