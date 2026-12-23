# liblogger

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/liblogger/actions/workflows/unit-tests.yml) |

A C library to log what a program does: eight levels, and one interface that a program shares with
its libraries. It is silent until the program names a destination. In development, with no release
yet.

## Features

- **The eight levels** of syslog, from emergency to debug.
- **Silent by itself:** a library can log, and still prints nothing until the program wants it.
- **Up to eight destinations,** each with a function of your own and the least important level that it
  takes.
- **A log call never fails for its caller,** and `errno` stays as it was. What gets lost is counted.
- **A text that was cut off says so,** and nobody has to check it: you hand over what `snprintf()` gave.
- **Any thread may log.**
- **No dependencies:** plain C11 and its standard library. It allocates nothing.

## Requirements

You need a C compiler that has the atomics of C11, such as `gcc` or `clang`.

## Installation

There is no release yet. To build the library yourself, clone the repository and run
`.github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`:

```bash
git clone https://github.com/adrian-tech-enthusiast/liblogger.git
cd liblogger
.github/build.sh
sudo .github/build.sh install
sudo ldconfig
```

## Usage

### Example: warnings on the screen

```c
#include <stdio.h>
#include <stdlib.h>
#include <logger.h>

// Takes each message to a stream.
static int print_message(const struct logger_message *message, void *context) {
  FILE *stream = context;
  int length = fprintf(stream, "%s: %s\n", message->source, message->text);
  if (length < 0) {
    return 1;
  }
  return 0;
}

int main(void) {
  // Warnings, errors and everything above.
  struct logger_destination screen = {print_message, stdout, LOGGER_WARNING};
  if (logger_add(&screen) != 0) {
    fprintf(stderr, "Error: the destination was refused.\n");
    return EXIT_FAILURE;
  }

  char text[100];
  int length = snprintf(text, sizeof(text), "only %d of %d runs finished.", 180, 200);
  logger_log(LOGGER_WARNING, "calibrate", text, length);

  // A text that is finished already has the length 0. Nobody listens to this one.
  logger_log(LOGGER_DEBUG, "calibrate", "the last run is over.", 0);

  logger_remove(&screen);
  return EXIT_SUCCESS;
}
```

It prints:

```
calibrate: only 180 of 200 runs finished.
```

### The levels

A smaller number is more important.

| Level | For |
|---|---|
| `LOGGER_EMERGENCY` | nothing works any more |
| `LOGGER_ALERT` | somebody has to act at once |
| `LOGGER_CRITICAL` | an important part has failed |
| `LOGGER_ERROR` | something failed, and the program goes on |
| `LOGGER_WARNING` | something looks odd, and nothing has failed |
| `LOGGER_NOTICE` | something normal that is worth to know |
| `LOGGER_INFO` | what the program does |
| `LOGGER_DEBUG` | details for whoever looks for a mistake |

### Good to know

- **A destination stays yours.** The logger keeps its address, so it has to stay as it is until
  `logger_remove()`. Add and remove destinations while only one thread runs.
- **Your function** can be called by several threads at once. It returns 0, or 1 when the message is
  lost. What it logs itself goes nowhere and counts as lost, because it would call itself without end.
- **In a loop that runs often,** ask `logger_is_on()` first. Otherwise `snprintf()` builds a text that
  nobody wants.
- **Never log in a signal handler:** a destination may write to a stream, and that isn't allowed there.
- **`logger_lost_count()`** tells how many messages got lost. A program can look at it before it ends.

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -llogger
```

## API

Each function is described in [`include/logger.h`](include/logger.h):

| Function | What it does |
|---|---|
| `logger_log()` | sends a message to each destination that takes its level |
| `logger_is_on()` | tells whether anybody listens at a level |
| `logger_add()` | adds a destination, a `struct logger_destination` |
| `logger_remove()` | removes it |
| `logger_lost_count()` | gives the number of messages that got lost |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
