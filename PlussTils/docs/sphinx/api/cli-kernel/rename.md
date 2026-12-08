# pluss kernel rename

[Back to the command reference](../cli.md) · [pluss kernel](../cli-kernel.md) · [Notebooks guide](../../manual/tils-notebook.md)

Gives a kernel another name. Nothing is built again. A notebook that used the old name asks for a kernel when it is
next opened.

```text
pluss kernel rename old new
```

A name uses letters, digits, `.`, `_` and `-`, and starts with a letter or a digit.

## Examples

### Example 1: renaming

```bash
pluss kernel rename research finance
```

```text
renamed the kernel 'research' to 'finance'
A notebook that used 'research' asks for its kernel when it is opened again: pick 'finance'.
```

```bash
pluss kernel list
```

```text
  name      path
  finance   ~/plussii
  pluss     ~/plussii
  reports   ~/plussii
```

### Example 2: a name already taken

```bash
pluss kernel rename finance reports
```

```text
A kernel called 'reports' is already installed: remove it first, or choose another name.
```

The command ends with exit code 1.

### Example 3: names that cannot be used

```bash
pluss kernel rename nowhere other
```

```text
No PlussII kernel is called 'nowhere' (installed: finance, pluss, reports).
```

The command ends with exit code 1.

```bash
pluss kernel rename finance "two words"
```

```text
'two words' cannot be a kernel's name: use letters, digits, '.', '_' and '-', starting with a letter or a digit.
```

The command ends with exit code 1.

```bash
pluss kernel rename finance research
```

```text
renamed the kernel 'finance' to 'research'
A notebook that used 'finance' asks for its kernel when it is opened again: pick 'research'.
```

## See also

[pluss kernel](../cli-kernel.md)
