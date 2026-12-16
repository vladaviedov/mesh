# mesh
![build](https://github.com/vladaviedov/mesh/actions/workflows/build.yml/badge.svg)

Unix shell implementation (incomplete) but with meta commands.

## Requirements

- C99-capable tool chain.
- GNU make.
- Yacc.
- Flex.
- [nanorl](https://github.com/vladaviedov/nanorl/) (for dynamic build)

## Build

By default, building dynamically links to the system-installed `nanorl`

```
git submodule update --init
make
```

### Static Linking

To compile and link statically to `nanorl`:

```
git submodule update --init
STATIC=1 make
```

### Development

- `make dev` - Generate `compile_flags.txt` for `clangd`.
- `make release` - Build release binary (same as `make`).
- `make debug` - Build debug binary.
- `make clean` - Remove build files.
