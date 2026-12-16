/**
 * @file core/vars.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.4.0
 * @date 2023-2026
 * @license GPLv3.0
 * @brief Environment variables.
 */
#define _POSIX_C_SOURCE 200809L
#include "vars.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <c-utils/vector.h>

#include "../util/helper.h"

typedef struct {
	char *key;
	char *value;
	int is_export;
} sh_var;

typedef vector sh_var_vector;

// Environment variable storage
static sh_var_vector *env_vars = NULL;
// Secret variable storage
static sh_var_vector *secret_vars = NULL;
// Export counter
static uint32_t export_count = 0;

static void set_internal(
	const sh_var_vector *store, const char *key, const char *value);
static const char *get_internal(const sh_var_vector *store, const char *key);
static char *sh_var_to_string(const sh_var *var);
static sh_var *find_sh_var(
	const sh_var_vector *store, const char *key, uint32_t *index);
static void delete_env_vars(void);

void vars_import(char *const *env) {
	// Reset env vars if populated
	if (env_vars != NULL) {
		delete_env_vars();
		export_count = 0;
	}

	env_vars = vec_new(sizeof(sh_var));
	while (*env != NULL) {
		char *copy = strdup(*env);

		char *key = strtok(copy, "=");
		char *value = strtok(NULL, "=");

		// Value may be NULL
		sh_var var = {
			.key = strdup(key),
			.value = (value == NULL) ? strdup("") : strdup(value),
			.is_export = 1,
		};

		free(copy);
		vec_push(env_vars, &var);

		env++;
		export_count++;
	}
}

char **vars_export(void) {
	if (env_vars == NULL) {
		return NULL;
	}

	char **env = ntmalloc(export_count, sizeof(char **));
	uint32_t index = 0;

	for (uint32_t i = 0; i < env_vars->count; i++) {
		const sh_var *entry = vec_at(env_vars, i);
		if (entry == NULL) {
			return NULL;
		}

		if (entry->is_export) {
			env[index] = sh_var_to_string(entry);
			index++;
		}
	}

	return env;
}

void vars_set(const char *key, const char *value) {
	if (env_vars == NULL) {
		env_vars = vec_new(sizeof(sh_var));
	}

	set_internal(env_vars, key, value);
}

void vars_secret_set(const char *key, const char *value) {
	if (secret_vars == NULL) {
		secret_vars = vec_new(sizeof(sh_var));
	}

	set_internal(secret_vars, key, value);
}

const char *vars_secret_get(const char *key) {
	if (secret_vars == NULL) {
		secret_vars = vec_new(sizeof(sh_var));
	}

	return get_internal(secret_vars, key);
}

const char *vars_get(const char *key) {
	if (env_vars == NULL) {
		env_vars = vec_new(sizeof(sh_var));
	}

	return get_internal(env_vars, key);
}

int vars_delete(const char *key) {
	if (env_vars == NULL) {
		env_vars = vec_new(sizeof(sh_var));
	}

	uint32_t index;
	sh_var *find_res = find_sh_var(env_vars, key, &index);
	if (find_res == NULL) {
		return -1;
	}

	return vec_erase(env_vars, index, NULL);
}

int vars_set_export(const char *key) {
	if (env_vars == NULL) {
		env_vars = vec_new(sizeof(sh_var));
	}

	sh_var *find_res = find_sh_var(env_vars, key, NULL);
	if (find_res == NULL) {
		return -1;
	}

	if (!find_res->is_export) {
		find_res->is_export = 1;
		export_count++;
	}

	return 0;
}

void vars_print_all(int export_flag) {
	if (env_vars == NULL) {
		return;
	}

	for (uint32_t i = 0; i < env_vars->count; i++) {
		const sh_var *entry = vec_at(env_vars, i);

		// If export is set, skip unexported
		if (export_flag && !entry->is_export) {
			continue;
		}

		// Export prefix
		if (export_flag) {
			printf("export ");
		}

		printf("%s=%s\n", entry->key, entry->value);
	}
}

/** Internal */

static void set_internal(
	const sh_var_vector *store, const char *key, const char *value) {
	sh_var *find_res = find_sh_var(store, key, NULL);

	if (find_res == NULL) {
		// Create new variable
		sh_var new_var = {
			.key = strdup(key),
			.value = (value == NULL) ? strdup("") : strdup(value),
			.is_export = 0,
		};
		vec_push(env_vars, &new_var);
	} else {
		// Update existing
		free(find_res->value);
		find_res->value = strdup(value);
	}
}

static const char *get_internal(const sh_var_vector *store, const char *key) {
	sh_var *find_res = find_sh_var(store, key, NULL);
	if (find_res == NULL) {
		return NULL;
	}

	return find_res->value;
}

/**
 * @brief Convert internal variable to export format.
 *
 * @param[in] var - Internal variable struct.
 * @return String representation; NULL on error.
 * @note Allocated return value.
 */
static char *sh_var_to_string(const sh_var *var) {
	size_t str_len = strlen(var->key) + strlen(var->value) + 1;
	char *str = ntmalloc(str_len, sizeof(char));

	if (snprintf(str, str_len + 1, "%s=%s", var->key, var->value) < 0) {
		return NULL;
	}

	return str;
}

/**
 * @brief Find shell variable entry by name.
 *
 * @param[in] store - Variable store.
 * @param[in] key - Variable name.
 * @param[out] index - If not NULL and item was found, places index here.
 * @return Shell variable structure; NULL on error.
 */
static sh_var *find_sh_var(
	const sh_var_vector *store, const char *key, uint32_t *index) {
	for (uint32_t i = 0; i < store->count; i++) {
		sh_var *entry = vec_at_mut(store, i);
		if (strcmp(entry->key, key) == 0) {
			if (index != NULL) {
				*index = i;
			}
			return entry;
		}
	}

	return NULL;
}

static void delete_env_vars(void) {
	for (uint32_t i = 0; i < env_vars->count; i++) {
		sh_var *item = vec_at_mut(env_vars, i);
		free(item->key);
		free(item->value);
	}

	vec_delete(env_vars);
	env_vars = NULL;
}
