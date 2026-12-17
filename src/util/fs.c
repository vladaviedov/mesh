/**
 * @file util/fs.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.4.0
 * @date 2024-2026
 * @license GPLv3.0
 * @brief Filesystem utility functions.
 */
#define _POSIX_C_SOURCE 200809L
#include "fs.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../core/vars.h"
#include "../util/error.h"

#define CONF_ROOT ".config/mesh/"
#define CONF_CTX (CONF_ROOT "ctx/")

static char *path_conf_ctx = NULL;

static int mkdir_p(char *path);

void fs_path_cat(char *path1, const char *path2) {
	uint32_t path1_len = strlen(path1);
	uint32_t path2_len = strlen(path2);

	// Only add slash if there isn't one already - try to avoid double slashes
	char path1_ending = path1[path1_len - 1];
	if (path1_ending != '/') {
		path1[path1_len] = '/';
		path1_len++;
	}

	// Theoretically, doing this without 'strcat' saves some 'strlen' calls
	memcpy(path1 + path1_len, path2, path2_len);

	// Add null-terminator
	path1[path1_len + path2_len] = '\0';
}

char *fs_path_malloc(void) {
	return malloc(sizeof(char) * PATH_MAX);
}

int fs_mkdir_p(const char *path) {
	char *path_copy = strdup(path);
	int res = mkdir_p(path_copy);

	free(path_copy);
	return res;
}

const char *fs_conf_ctx(void) {
	if (path_conf_ctx == NULL) {
		path_conf_ctx = malloc(sizeof(char) * PATH_MAX);
		strcpy(path_conf_ctx, vars_get("HOME"));

		fs_path_cat(path_conf_ctx, CONF_CTX);
	}

	return path_conf_ctx;
}

char *fs_real_cwd(void) {
	char *buf = fs_path_malloc();
	if (getcwd(buf, PATH_MAX) == NULL) {
		print_error(
			"failed to access working directory: %s\n", strerror(errno));
		free(buf);
		return NULL;
	}

	return buf;
}

char *fs_realpath(const char *path) {
	if (path == NULL) {
		return NULL;
	}

	char *buf = strdup(path);
	char *trav = strchr(buf, '/');
	while (trav != NULL) {
		// Terminate string at slash
		char bak = *(trav + 1);
		*(trav + 1) = '\0';

		// Stat the directory
		struct stat st;
		if (lstat(buf, &st) < 0) {
			print_error(
				"failed to stat directory at %s: %s\n", buf, strerror(errno));
			free(buf);
			return NULL;
		}

		// If link, expand it
		if (S_ISLNK(st.st_mode)) {
			char *link_buf = fs_path_malloc();
			int32_t new_size = readlink(buf, link_buf, PATH_MAX);
			if (new_size < 0) {
				print_error(
					"failed to access link at %s: %s\n", buf, strerror(errno));
				free(buf);
				free(link_buf);
				return NULL;
			}

			// Restart with new buffer
			link_buf[new_size] = '\0';
			free(buf);
			buf = link_buf;
			trav = strchr(link_buf, '/');
			continue;
		}

		// Restore state
		*(trav + 1) = bak;
		trav = strchr(trav + 1, '/');
	}

	return buf;
}

void fs_normalize(char *path) {
	if (path == NULL) {
		return;
	}

	// Save start pointer
	char *dest = path;

	// Each slash must be paired so, no more than PATH_MAX / 2 tokens
	char *tokens[PATH_MAX / 2];
	uint32_t head = 0;

	// Break into tokens
	char *token = strtok(path, "/");
	while (token != NULL) {
		if (strcmp(token, ".") == 0) {
			// Skip current dir
		} else if (strcmp(token, "..") == 0) {
			// Pop previous token
			head--;
		} else {
			// Push token
			tokens[head++] = token;
		}

		token = strtok(NULL, "/");
	}

	// Reconstruct path
	*dest++ = '/';
	for (uint32_t i = 0; i < head; i++) {
		uint32_t len = strlen(tokens[i]);
		memmove(dest, tokens[i], len);
		dest += len;

		if (i != head - 1) {
			*dest++ = '/';
		}
	}
	*dest = '\0';
}

/**
 * @brief Recursive helper for 'fs_mkdir_p'.
 *
 * @param[in] path - Copied path.
 * @return 0 on success; -1 on error.
 */
static int mkdir_p(char *path) {
	char *last_slash = strrchr(path, '/');

	// If there is a slash and it's not the root slash, need to recurse higher
	if (last_slash != NULL && last_slash != path) {
		*last_slash = '\0';

		if (mkdir_p(path) < 0) {
			return -1;
		}

		// Restore path
		*last_slash = '/';
	}

	// If already exists, it's fine
	if (mkdir(path, 0755) == 0 || errno == EEXIST) {
		return 0;
	}

	return -1;
}
