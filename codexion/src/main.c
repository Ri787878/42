/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ridias <ridias@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 09:59:26 by ridias            #+#    #+#             */
/*   Updated: 2026/12/03 18:11:55 by ridias           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_codex		*cdx;
	int			parse_code;
	t_config	config;
	int			result;

	if (argc != 9)
		return (print_to_stderr("[ERROR] expected 8 arguments."));
	parse_code = parse_arguments(argv, &config);
	if (parse_code < 0)
		return (parse_code);
	cdx = init_codexion_struct(&config);
	if (cdx == NULL)
		return (-30);
	result = allocate_arrays(cdx);
	if (result < 0)
	{
		free_codexion_struct(cdx);
		return (result);
	}
	result = codexion(cdx);
	return (result < 0);
}
