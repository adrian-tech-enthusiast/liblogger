# liblogger

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/liblogger/actions/workflows/unit-tests.yml) |

A C library to log what a program does: eight levels, and one interface that a program shares with
its libraries. It is silent until the program names a destination. The levels are those of syslog,
from [RFC 5424](https://www.rfc-editor.org/rfc/rfc5424), and the one shared interface is the idea of
[PSR-3](https://www.php-fig.org/psr/psr-3/).

## Features

- **The eight levels** of syslog, from emergency to debug.
- **Silent by itself:** a library can log, and still prints nothing until the program wants it.
- **Up to eight destinations,** each with the least important level that it takes: a screen, a file,
  or a function of your own.
- **A screen or a file is one call,** and the library keeps what it needs for it.
- **Two forms of a line:** `Warning: ...` for a screen, and one with the time and the source for a
  file.
- **A log call never fails for its caller,** and `errno` stays as it was. What gets lost is counted.
- **Each refusal says why:** a call that adds or removes something gives a status, and
  `logger_status_text()` has a sentence for it.
- **A message with numbers is one call,** as with `printf()`, and the compiler compares each value
  with the format. Nothing is formatted when nobody listens.
- **A message about a file is one call too,** with the path and the reason. A long path shows its
  end.
- **A text that is too long says so,** with ` [cut off]` at its end. The cut never stands in the
  middle of a letter of UTF-8.
- **A recorder for your tests:** it keeps the messages as text, so one comparison shows what a
  program said.
- **Any thread may log.** One line is one write, so the lines of two threads never mix.
- **Nothing else to install:** plain C11 and its standard library. It allocates nothing.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 5424, The Syslog Protocol](https://www.rfc-editor.org/rfc/rfc5424) (IETF, 2009, standards track), section 6.2.1, table 2 | the eight levels with their numbers, from 0 for an emergency to 7 for debug | `enum logger_level` |
| [PSR-3, Logger Interface](https://www.php-fig.org/psr/psr-3/) (PHP-FIG), section 1.1 | the idea of one interface through which every library of a program logs, and of one function that takes the level first | `logger_log()` |

- **Only the levels are from RFC 5424,** which calls them severities, and level 6 "Informational".
  The library doesn't write the message format of syslog, and it sends nothing to a syslog server.
- **The rules of UTF-8 are in another library,**
  [libutf8](https://github.com/adrian-tech-enthusiast/libutf8): where a letter ends, and what a
  control character is.
- **PSR-3 is for PHP, and has more:** a method for each level, placeholders in a message, and a
  context beside it. Here, four levels have a function with their name, and a message is a finished
  text or one of `printf()`. An unknown level counts as a lost message, where PSR-3 asks for an
  exception.

## Requirements

You need a C compiler that has the atomics of C11, such as `gcc` or `clang`. One header,
`logger_rule_exceptions.h`, also needs an attribute that these two have. A program for another
compiler can leave it out.

To build the library, you need two more, and `.github/build.sh` fetches them. All of
[libutf8](https://github.com/adrian-tech-enthusiast/libutf8) is in a header, so it becomes a part of
liblogger, and a program never needs it. Only the tests need
[libtest](https://github.com/adrian-tech-enthusiast/libtest).

## Installation

The newest version is on the [releases
page](https://github.com/adrian-tech-enthusiast/liblogger/releases). These commands install version
3.1.0:

1. Download the library and its four headers:

   ```bash
   VERSION=v3.1.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/liblogger/releases/download/$VERSION/liblogger.so.3 -o /usr/local/lib/liblogger.so.3
   sudo ln -sf liblogger.so.3 /usr/local/lib/liblogger.so
   for header in logger logger_recorder logger_rule_exceptions logger_status_codes; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/liblogger/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep liblogger.so
   ```

To put the library into your program instead, link `liblogger.a` from the same release. To build
the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example: warnings on the screen

```c
#include <stdio.h>
#include <stdlib.h>
#include <logger.h>
#include <logger_rule_exceptions.h>

int main(void) {
  // Warnings, errors and everything above go to the screen, in the short form.
  enum logger_status status = logger_add_stream(stderr, LOGGER_WARNING, LOGGER_SHORT);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: cannot log to the screen. %s\n", reason);
    return EXIT_FAILURE;
  }

  logger_log_text(LOGGER_WARNING, "calibrate", "only %d of %d runs finished.", 180, 200);
  logger_error("calibrate", "the file with the results is missing.");

  // Nobody listens to this one.
  logger_debug("calibrate", "the last run is over.");

  status = logger_remove_stream(stderr);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: cannot stop logging to the screen. %s\n", reason);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

It prints:

```text
Warning: only 180 of 200 runs finished.
Error: the file with the results is missing.
```

`logger_log_text()` has a header of its own. It takes any number of values, and has an attribute for
the compiler. Both aren't in the rules for the code of this library, and the header says why it has
them all the same. In your program, the compiler warns when a value doesn't fit its `%d` or `%s`.

### Example: a file that can't be opened

```c
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <logger.h>

int main(void) {
  enum logger_status status = logger_add_stream(stderr, LOGGER_WARNING, LOGGER_SHORT);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
    return EXIT_FAILURE;
  }

  const char *path = "no_folder/settings.csv";
  FILE *file = fopen(path, "r");
  if (file == NULL) {
    const char *reason = strerror(errno);
    logger_log_file(LOGGER_WARNING, "settings", "cannot open", path, reason);
    return EXIT_SUCCESS;
  }
  fclose(file);
  return EXIT_SUCCESS;
}
```

It prints:

```text
Warning: cannot open 'no_folder/settings.csv': No such file or directory.
```

The reason can also be the sentence of a status, such as `logger_status_text()` gives. It has its
full stop already, and gets no second one. Without a reason, hand over `NULL`.

### Example: everything in a file, with the time

The library reads no clock: you give the function that writes the time. It has to be safe with
threads, so it can't use `gmtime()`. `gmtime_r()` is from POSIX.

```c
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <logger.h>

static bool write_time(char *text_out, size_t size) {
  time_t now = time(NULL);
  struct tm parts;
  if (gmtime_r(&now, &parts) == NULL) {
    return false;
  }
  size_t length = strftime(text_out, size, "%Y-%m-%d %H:%M:%S", &parts);
  return length > 0;
}

int main(void) {
  FILE *log = fopen("program.log", "a");
  if (log == NULL) {
    fprintf(stderr, "Error: cannot open program.log.\n");
    return EXIT_FAILURE;
  }

  // Without a buffer, logger_lost_count() is right with several threads too.
  if (setvbuf(log, NULL, _IONBF, 0) != 0) {
    fprintf(stderr, "Error: cannot take the buffer from program.log.\n");
    fclose(log);
    return EXIT_FAILURE;
  }
  logger_set_time(write_time);
  enum logger_status status = logger_add_stream(log, LOGGER_DEBUG, LOGGER_LONG);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: cannot log to program.log. %s\n", reason);
    fclose(log);
    return EXIT_FAILURE;
  }

  logger_info("calibrate", "200 runs start.");
  logger_warning("calibrate", "only 180 of 200 runs finished.");

  // The logger lets go of the file first, and then it is closed.
  status = logger_remove_stream(log);
  int close_status = fclose(log);
  if (status != LOGGER_OK || close_status != 0 || logger_lost_count() > 0) {
    fprintf(stderr, "Warning: program.log is not complete.\n");
  }
  return EXIT_SUCCESS;
}
```

The file then ends with:

```text
2026-12-22 21:05:12 INFO calibrate: 200 runs start.
2026-12-22 21:05:12 WARNING calibrate: only 180 of 200 runs finished.
```

### Example: a function of your own

A destination is a function, so messages can go anywhere: to a window, or to a list in a test. This
one only counts them, and the program can end with an error when something went wrong on the way.

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <logger.h>

static bool count_message(const struct logger_message *message, void *context) {
  int *count = context;
  (void)message;
  (*count)++;
  return true;
}

int main(void) {
  int warning_count = 0;
  struct logger_destination counter = {
    .write_message = count_message,
    .context = &warning_count,
    .lowest_level = LOGGER_WARNING,
  };
  enum logger_status status = logger_add_destination(&counter);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: cannot count the warnings. %s\n", reason);
    return EXIT_FAILURE;
  }

  logger_info("calibrate", "200 runs start.");
  logger_warning("calibrate", "only 180 of 200 runs finished.");
  status = logger_remove_destination(&counter);

  printf("%d warning.\n", warning_count);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: cannot stop counting. %s\n", reason);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

It prints:

```text
1 warning.
```

### Example: test what a program says

A recorder is a destination that keeps every message as a line of text. So a test compares one text,
and sees the level, the source, the words, and whether there was a second message.

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <logger.h>
#include <logger_recorder.h>

// The function that is tested.
static int set_rate(double rate) {
  if (!(rate >= 0.0)) {
    logger_error("settings", "the rate is below 0.");
    return 1;
  }
  return 0;
}

// Count the checks that fail for one rate: the status, and what was logged since the last check.
static int check_rate(struct logger_recorder *recorder, double rate, int status, const char *text) {
  int rate_status = set_rate(rate);
  const char *recorded = logger_recorder_take(recorder);
  return (rate_status != status) + (strcmp(recorded, text) != 0);
}

int main(void) {
  struct logger_recorder recorder;
  enum logger_status status = logger_recorder_start(&recorder);
  if (status != LOGGER_OK) {
    const char *reason = logger_status_text(status);
    fprintf(stderr, "Error: cannot record the messages. %s\n", reason);
    return EXIT_FAILURE;
  }

  int failure_count = check_rate(&recorder, -1.0, 1, "ERROR settings: the rate is below 0.\n");
  failure_count += check_rate(&recorder, 0.5, 0, "");
  status = logger_recorder_stop(&recorder);
  if (failure_count != 0 || status != LOGGER_OK) {
    printf("A check failed.\n");
    return EXIT_FAILURE;
  }
  printf("Every check passed.\n");
  return EXIT_SUCCESS;
}
```

It prints:

```text
Every check passed.
```

A recorder that doesn't run, or that has no more room, says so in its text. So it never looks silent
by mistake.

### The levels

A smaller number is more important.

| Level | For |
|---|---|
| `LOGGER_EMERGENCY` | nothing works any more |
| `LOGGER_ALERT` | somebody has to act at once |
| `LOGGER_CRITICAL` | an important part has failed |
| `LOGGER_ERROR` | something failed, and the program goes on |
| `LOGGER_WARNING` | something looks odd, and nothing has failed |
| `LOGGER_NOTICE` | something normal that is worth knowing |
| `LOGGER_INFO` | what the program does |
| `LOGGER_DEBUG` | details for whoever looks for a mistake |

### Good to know

- **A stream stays open** until `logger_remove_stream()`. Close the file only after that. For
  another level or another form, remove the stream and add it again.
- **A destination of your own stays in its place.** The logger keeps its address, so it has to be as
  it is until `logger_remove_destination()`. A local variable is gone when its function returns, and
  the next message could crash the program.
- **Add and remove streams and destinations, and set the time,** while no other thread logs, calls
  `logger_is_on()`, adds or removes: none of this has a lock.
- **Your function** can be called by several threads at once. It gives true when the message is
  where it belongs, and false when it is lost. What it logs itself goes nowhere, because it would
  call itself without end. It counts as lost when a destination takes its level. Your function can't
  add or remove a destination or a stream. And it has to return: after a `longjmp()` out of it,
  every later message of that thread is lost.
- **A text that comes from outside is never a format.** A name from a file can hold a `%`. Write
  `logger_error(source, name)`, or `logger_log_text(level, source, "%s", name)`.
- **In a loop that runs often,** `logger_log_text()` costs nearly nothing when nobody listens. Ask
  `logger_is_on()` yourself before you build a text in another way.
- **Never log in a signal handler:** a destination may write to a stream, and that isn't allowed
  there.
- **`logger_lost_count()`** tells how many messages got lost. A program can look at it before it
  ends. When several threads write to a stream with a buffer, and the disk is full, many of the lost
  ones can be missing in the count. Without a buffer it is exact: `stderr` has none, and `setvbuf()`
  takes it from a file, as in the example above. That costs no time, because each line is flushed
  anyway.
- **A message is one line of a stream.** Each control character in it becomes one space. A line of
  more than 1,024 bytes ends with ` [cut off]`. Only the time is cut without this mark, when it has
  more than 63 bytes.
- **A disk that fills up can leave half a line.** The next message that goes through stands right
  behind it.
- **A pipe whose reader is gone ends the program,** with the signal `SIGPIPE` of POSIX, as when
  somebody closes the program behind a `|`. When your program ignores this signal, the message
  counts as lost.

### Compiling

Save an example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -llogger
```

With the static library, the program needs no other file when it runs:

```bash
gcc -o my_program my_program.c liblogger.a
```

## API

Each function is described in [`include/logger.h`](include/logger.h), and the recorder in
[`include/logger_recorder.h`](include/logger_recorder.h).
[`include/logger_status_codes.h`](include/logger_status_codes.h) has every answer of a call that
adds or removes something:

| Function | What it does |
|---|---|
| `logger_log()` | sends a message to each destination that takes its level |
| `logger_error()`, `logger_warning()`, `logger_info()`, `logger_debug()` | the same, with the level in the name |
| `logger_log_file()` | sends a message about a file: what happened, its path, and why |
| `logger_log_text()` | sends a message with values in it, as `printf()` writes them. It is in [`include/logger_rule_exceptions.h`](include/logger_rule_exceptions.h) |
| `logger_is_on()` | tells whether anybody listens at a level |
| `logger_add_stream()` | writes each message to a stream too, as one line |
| `logger_remove_stream()` | stops it, so that the stream can be closed |
| `logger_set_time()` | says who writes the time of a line in the long form |
| `logger_add_destination()` | adds a `struct logger_destination`, with a function of your own |
| `logger_remove_destination()` | removes it |
| `logger_write_line()` | writes a message as the line that a stream gets, into an array of `LOGGER_LINE_TEXT_SIZE` bytes |
| `logger_lost_count()` | gives the number of messages that got lost |
| `logger_recorder_start()` | starts to keep all messages in a `struct logger_recorder` |
| `logger_recorder_take()` | gives those since the last call as one text |
| `logger_recorder_stop()` | stops it |
| `logger_status_text()` | gives the sentence for an answer |

### Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## How it is built

A message goes to every destination that takes its level. Three files in `src/` are the way of a
message. `logger.c` needs the delivery and the list, the delivery needs the list, and the list needs
nothing:

| File | What it does |
|---|---|
| `logger.c` | takes a message from the program, and formats it: is the call right, and does anybody listen? |
| `logger_delivery.c` | hands the message to each destination that takes its level, and counts lost ones |
| `logger_destinations.c` | the list of destinations: who listens, and from which level on |

The next three are the two destinations that the library has itself, and the line that both write.
The last one has the sentence for each answer:

| File | What it does |
|---|---|
| `logger_stream.c` | the streams, and the destination of each |
| `logger_recorder.c` | the destination that keeps the messages for a test |
| `logger_line.c` | makes one line of text from a message, with the time when there is one |
| `logger_status_codes.c` | `logger_status_text()` |

So this happens in `logger_log(LOGGER_WARNING, "calibrate", "only 180 of 200 runs finished.")`:
`logger.c` looks at the level, the source and the text, and asks `logger_is_on()`. When nobody takes
warnings, the call ends there. Otherwise `logger_delivery.c` marks that this thread hands out a
message, and goes from one destination that takes warnings to the next. It calls the function of
each one, and counts the message as lost when the answer is false. For a stream, this function is in
`logger_stream.c`. It lets `logger_line.c` build the line, and writes it with one call. The line
asks libutf8 for each control character, and for the place where it can be cut.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 2.2.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> liblogger by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/liblogger

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
