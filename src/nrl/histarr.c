/**
 * @file nrl/histarr.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.4.0
 * @date 2026
 * @license GPLv3.0
 * @brief History arrow handler for nanorl.
 */
#define _POSIX_C_SOURCE 200809L
#include "histarr.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <nanorl/escape.h>
#include <nanorl/nanorl.h>

#include "../ext/context.h"

static nrl_state history_arrow(const nrl_state *state, nrl_escape code);

// Current history position
static uint32_t arrow_pos = 0;

nrl_escape_handler histarr_arrow_up = {
	.id = NRL_ESC_KEY_UP,
	.format = NRL_DF_UTF8,
	.func = &history_arrow,
};
nrl_escape_handler histarr_arrow_down = {
	.id = NRL_ESC_KEY_DOWN,
	.format = NRL_DF_UTF8,
	.func = &history_arrow,
};

void histarr_reset_pos(void) {
	arrow_pos = 0;
}

static nrl_state history_arrow(const nrl_state *state, nrl_escape code) {
	const context *ctx = context_get("history");

	if (code == NRL_ESC_KEY_UP && arrow_pos < ctx->commands.count) {
		arrow_pos++;
	} else if (code == NRL_ESC_KEY_DOWN && arrow_pos > 0) {
		arrow_pos--;
	} else {
		nrl_state same = {
			.line.utf8_line = strdup(state->line.utf8_line),
			.cursor = state->cursor,
		};

		return same;
	}

	if (arrow_pos == 0) {
		nrl_state new_state = {
			.line.utf8_line = strdup(""),
			.cursor = 0,
		};

		return new_state;
	}

	char *const *cmd = vec_at(&ctx->commands, ctx->commands.count - arrow_pos);
	nrl_state new_state = {
		.line.utf8_line = strdup(*cmd),
		.cursor = strlen(*cmd),
	};

	return new_state;
}
