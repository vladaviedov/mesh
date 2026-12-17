/**
 * @file core/builtins.c
 * @author Vladyslav Aviedov <vladaviedov at protonmail dot com>
 * @version 0.4.0
 * @date 2023-2026
 * @license GPLv3.0
 * @brief Shell built-ins.
 */
#define _POSIX_C_SOURCE 200809L
#include "builtins.h"

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <c-utils/vector.h>

#include "../util/error.h"
#include "../util/fs.h"
#include "../util/helper.h"
#include "vars.h"

// Builtin table entry
// Note: typedef in header
struct builtin {
	const char *name;
	cmd_res (*const func)(uint32_t argc, char **argv);
};

// Builtin functions
static cmd_res shell_exit(uint32_t argc, char **argv);
static cmd_res shell_cd(uint32_t argc, char **argv);
static cmd_res shell_set(uint32_t argc, char **argv);
static cmd_res shell_export(uint32_t argc, char **argv);
static cmd_res shell_exec(uint32_t argc, char **argv);
static cmd_res shell_true(unused uint32_t argc, unused char **argv);
static cmd_res shell_false(unused uint32_t argc, unused char **argv);
static cmd_res shell_pwd(uint32_t argc, char **argv);

// Builtin registry
static const builtin registry[] = {
	{ .name = "exit", .func = &shell_exit },
	{ .name = "cd", .func = &shell_cd },
	{ .name = "set", .func = &shell_set },
	{ .name = "export", .func = &shell_export },
	{ .name = "exec", .func = &shell_exec },
	{ .name = "true", .func = &shell_true },
	{ .name = "false", .func = &shell_false },
	{ .name = "pwd", .func = &shell_pwd },
};
static const size_t registry_length = sizeof(registry) / sizeof(builtin);

int pure_assign(uint32_t count, char **args, int export_flag) {
	for (uint32_t i = 0; i < count; i++) {
		char *key = strtok(args[i], "=");
		char *value = strtok(NULL, "=");

		vars_set(key, value);
		if (export_flag) {
			if (vars_set_export(key) < 0) {
				return -1;
			}
		}
	}

	return 0;
}

const builtin *search_builtins(const char *name) {
	for (size_t i = 0; i < registry_length; i++) {
		if (strcmp(registry[i].name, name) == 0) {
			return registry + i;
		}
	}

	return NULL;
}

int run_builtin(const builtin *cmd, string_vector *args) {
	return cmd->func(args->count, args->data);
}

/** Builtin implementations */

static cmd_res shell_exit(uint32_t argc, char **argv) {
	if (argc > 2) {
		print_error("exit: too many arguments\n");
		return CMDRES_USAGE;
	}

	if (argc == 2) {
		char *end;
		int code = strtol(argv[1], &end, 10);

		// If string is not only numbers
		if (*end != '\0') {
			print_error("exit: invalid exit code '%s'\n", argv[1]);
			return CMDRES_EXIT;
		}

		exit(code);
	}

	exit(EXIT_SUCCESS);
}

static cmd_res shell_cd(uint32_t argc, char **argv) {
	if (argc > 2) {
		print_error("cd: too many arguments\n");
		return CMDRES_USAGE;
	}

	// Get target path
	const char *path = (argc == 1) ? vars_get("HOME") : argv[1];
	if (path == NULL) {
		print_error("cd: failed to navigate to $HOME");
		return CMDRES_GENERAL;
	}

	if (strcmp(path, "-") == 0) {
		if ((path = vars_get("OLDPWD")) == NULL) {
			print_error("cd: nowhere to go\n");
			return CMDRES_GENERAL;
		}

		printf("%s\n", path);
	}

	if (chdir(path) < 0) {
		print_error("cd: %s: %s\n", path, strerror(errno));
		return CMDRES_GENERAL;
	}

	// Compute new logical path
	char *new_path;
	if (path[0] == '/') {
		new_path = strdup(path);
	} else {
		const char *saved_pwd = vars_secret_get("PWD");
		if (saved_pwd == NULL) {
			new_path = fs_real_cwd();
		} else {
			new_path = fs_path_malloc();
			strcpy(new_path, saved_pwd);
			fs_path_cat(new_path, path);
			fs_normalize(new_path);
		}
	}

	// Update vars
	vars_set("OLDPWD", vars_get("PWD"));
	vars_set("PWD", new_path);
	vars_secret_set("PWD", new_path);
	free(new_path);

	return CMDRES_OK;
}

static cmd_res shell_set(uint32_t argc, char **argv) {
	if (argc > 1) {
		// TODO: implement
		print_error("set: this function is not implemented");
		return CMDRES_USAGE;
	}

	vars_print_all(0);
	return CMDRES_OK;
}

static cmd_res shell_export(uint32_t argc, char **argv) {
	if (argc == 1) {
		vars_print_all(1);
		return CMDRES_OK;
	}

	pure_assign(argc - 1, argv + 1, 1);
	return CMDRES_OK;
}

static cmd_res shell_exec(uint32_t argc, char **argv) {
	if (argc == 1) {
		return CMDRES_OK;
	}

	extern char **environ;
	environ = vars_export();

	signal(SIGINT, SIG_DFL);
	signal(SIGQUIT, SIG_DFL);

	// First argument is skipped
	char **exec_argv = argv + 1;
	execvp(exec_argv[0], exec_argv);

	print_error("exec: %s: command not found\n", exec_argv[0]);
	return CMDRES_GENERAL;
}

static cmd_res shell_true(unused uint32_t argc, unused char **argv) {
	return CMDRES_OK;
}

static cmd_res shell_false(unused uint32_t argc, unused char **argv) {
	return CMDRES_GENERAL;
}

static cmd_res shell_pwd(uint32_t argc, char **argv) {
	bool flag_p = false;
	for (uint32_t i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-P") == 0) {
			flag_p = true;
		} else if (strcmp(argv[i], "-L") == 0) {
			flag_p = false;
		}
	}

	const char *saved_pwd = vars_secret_get("PWD");
	if (flag_p || saved_pwd == NULL) {
		char *real_pwd = fs_real_cwd();
		printf("%s\n", real_pwd);
		free(real_pwd);
		return CMDRES_OK;
	}

	printf("%s\n", saved_pwd);
	return CMDRES_OK;
}
