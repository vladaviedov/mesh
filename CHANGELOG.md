# Changelog

## 0.5.0 (draft)

- New meta commands:
    - `:store where`
- Fix store paths and loading issues

## 0.4.0

- Add context store (saving contexts to disk)
- Disable warnings in release builds
- New meta commands:
    - `:add`
    - `:replace`
    - `:ctx import` / `:ctx export`
    - `:store load/ls/edit/reload/save`
- New aliases:
    - `:a` -> `:add`
    - `:r` -> `:replace`
    - `:c` -> `:ctx`
- Add library: `vladaviedov/nanorl`
- Migrate to `nanorl 2.0`
- Implement up/down arrow navigation on history
- Current issues:
    - Async lists are parsed but not implemented
- Allow Unicode characters to be used (UTF-8)

## 0.3.0

- Add variable scope, positional arguments
- Implement `$@` and `$#`
- License with GPLv3.0
- Add library: `vladaviedov/c-utils`
- Replace old parser with a Flex/Yacc parser
- Add grammar rules to parse:
    - sequential lists
    - conditional lists
    - pipes
    - redirections
    - variable assignments
    - simple commands
    - async (parsed but not implemented)
- Implemente conditional lists
- Use `nanorl` (c-utils) for input handling
    - Able to process input larger than 1024 characters
- Use `git describe` for version number
- Merge absolute and relative indexing
    - Absolute indices accessible with positive numbers
    - Relative indices accessible with negative numbers
- New meta commands:
    - `:hcf`
- Remove meta commands:
    - `:abs` (obsolete)
- Current issues:
    - Command substitution is disabled for now (nanorl issue)
    - Interrupt signal handling is hacky (nanorl issue)
    - Async lists are parsed but not implemented

## 0.2.0

- Implement variable and command expansion
- Implement some `:ctx` subcommands
- `:asroot` can now use both sudo and doas or environment `ASROOTCMD`
- Save command execution result (`$?`)

## 0.1.0

- Implement vector library
- Implement command entry, parsing and splitting
- Implement normal command lists (semicolon separated)
- Implement running external programs via `exec`
- New built-ins:
    - `exit`
    - `cd`
    - `set`
    - `export`
    - `exec`
- New meta commands:
    - `:asroot`
    - `:abs`
    - `:ctx`
