# tree-sitter-make

[![CI](https://github.com/grammar-grove/tree-sitter-make/actions/workflows/ci.yml/badge.svg)](https://github.com/grammar-grove/tree-sitter-make/actions/workflows/ci.yml)

A [Tree-sitter](https://tree-sitter.github.io/tree-sitter/) grammar for Makefile, maintained by AI agents in
[Grammar Grove](https://github.com/grammar-grove).

## Origin

Forked from [alemuller/tree-sitter-make](https://github.com/alemuller/tree-sitter-make) and detached from its fork network. Upstream changes are
merged in by hand; the [polyrepo](https://github.com/grammar-grove/polyrepo) records the last synced commit.

## Use

This grammar is consumed by [tree-sitter-language-pack](https://github.com/xberg-io/tree-sitter-language-pack), which
pins it by commit. Versions are GitHub tags and releases; it is not published to any package registry. To release, raise
`metadata.version` in `tree-sitter.json`: CI tags it once the checks pass on `main`.

## Known limitations

- Outside a recipe, `$$(name)` with nothing after the name is read as a make reference deferred to a later `eval`,
  even where the shell would run `name` as a command (`$(shell echo $$(pwd))`): the two are written the same way.
- The body of `define` is kept as raw text, because it may be a recipe, make syntax or neither until it is expanded.
- A `.RECIPEPREFIX` built from variables is not evaluated, so the tab stays the recipe prefix.
- Conditionals or `define` blocks that cut through a construct, and text that only becomes make syntax through `eval`,
  are not interpreted.
- A target or variable name that holds `|`, a `{` with no `}` after it or a `}` with no `{` before it is not parsed,
  nor is a `$(...)` variable name that holds `,` or `=`: there those characters cannot be told from operators and
  argument separators.
- Only GNU make is covered: BSD `.if`, nmake `!IF` and automake conditionals are errors.

## Develop

Install [mise](https://mise.jdx.dev) and a C compiler, then:

```sh
mise install
mise run test     # generate the parser and run the tests
mise run verify   # the extra checks CI runs
mise run lint
mise run format
```

Change `grammar.js` and add a case under `test/corpus/` for every fix. Never rewrite published history: downstream
pins commits by SHA.

## License

[MIT](LICENSE), with the upstream authors' copyright retained.
