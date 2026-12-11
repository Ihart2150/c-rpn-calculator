# RPN Stack Calculator (C)

A command-line calculator written in C that uses reverse Polish notation (RPN). Instead of typing `3 + 4`, you enter the numbers first and then the operator, and values are kept on a stack. The stack is a singly linked list built by hand with `malloc` and `free`.

## Build and run

```
gcc -Wall -Wextra -o rpn *.c
./rpn
```

Every prompt and result is also written to `prog5_log.txt`.

## Example session

```
Empty Stack
# 5
1: 5
# 3
2: 5
1: 3
# +
1: 8
# 2
2: 8
1: 2
# *
1: 16
# hello
2: 16
1: hello
# world
3: 16
2: hello
1: world
# +
2: 16
1: helloworld
# q
```

Level 1 is the top of the stack and is printed last.

## Commands

| Input | What it does |
|---|---|
| a number (`42`, `-7`, `3.14`) | Pushes an integer or floating-point value |
| lowercase text (`hello`) | Pushes a string of up to 32 characters (letters, digits, and spaces) |
| `+` | Adds the top two values. If either is a string, joins them into one string |
| `-`, `*`, `/` | Subtracts, multiplies, or divides the top two values |
| `d` | Drops the top value |
| `r` | Rolls the stack, moving the bottom value to the top |
| `q` | Quits |

The stack holds at most 5 values. Pushing a sixth discards the oldest one.

## Error handling

- `Bad Input`: the line is empty, too long, out of range for a number, or contains characters that are not allowed
- `Insufficient Arguments`: not enough values on the stack for the command
- `Bad Arguments`: the operation does not apply, such as subtracting a string or dividing by zero

## How it works

- **Linked-list stack.** Each value is a heap-allocated `Level` node holding its type (integer, float, or string) and its value. Pushing and popping use `malloc` and `free`.
- **Input validation.** Each line is classified by hand. Numbers are parsed with `strtol` and `strtod`, and `errno` is checked for range errors.
- **Mixed types.** Integer math stays in integers, and mixing integers with floats gives a float.
- **Variadic logging.** The `out()` function uses `va_list` and `va_copy` to send the same formatted text to both the screen and the log file.
