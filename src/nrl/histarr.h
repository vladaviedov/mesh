/**
 * @file nrl/histarr.h
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.4.0
 * @date 2026
 * @license GPLv3.0
 * @brief History arrow handler for nanorl.
 */
#pragma once

#include <nanorl/escape.h>
#include <nanorl/nanorl.h>

/**
 * @var histarr_arrow_up
 * History arrow: arrow up handler.
 */
extern nrl_escape_handler histarr_arrow_up;

/**
 * @var histarr_arrow_down
 * History arrow: arrow down handler
 */
extern nrl_escape_handler histarr_arrow_down;

/**
 * @brief Reset cursor position inside the history.
 */
void histarr_reset_pos(void);
