# Upgrading liblogger

What a program has to change for each new major version of liblogger, with the newest first.

## From version 2 to version 3

The type of a function says now which kind of answer it gives. The compiler finds each of these
places:

| Version 2 | Version 3 |
|---|---|
| a function for messages that gives an `int`: 0, or any other number for a lost message | it gives a `bool`: true, or false for a lost message |
| `length = snprintf(text, sizeof(text), "only %d runs.", count)` and then `logger_log_formatted(level, source, text, length)` | `logger_log_text(level, source, "only %d runs.", count)`, with `#include <logger_rule_exceptions.h>` |
| a `struct logger_stream`, `destination = logger_stream_destination(&stream, level)`, and `logger_add_destination(&destination)` | `logger_add_stream(file, level, form)`. The two variables go away |
| `logger_remove_destination(&destination)` for a stream | `logger_remove_stream(file)` |
| `write_time` of a `struct logger_stream` | `logger_set_time(write_time)`, once for all streams |
| `target.write_message(message, target.context)` with the destination of a stream, in a function of your own | `length = logger_write_line(message, form, line, sizeof(line))` with `char line[LOGGER_LINE_TEXT_SIZE]`, and then `fwrite(line, 1, length, file)` |
| a function for the time that gives an `int`: 0, or any other number when there is no time | it gives a `bool`: true, or false when there is no time |

An old compiler only warns of them. Look at each warning of such a function: 0 was good, and false is
bad.

The compiler finds nothing here:

- **A text of `logger_log_text()`** has 1,023 bytes at most. Each line is the same as before, because
  it has no room for more. A destination of your own gets those bytes with `is_cut_off`, where
  version 2 gave it the whole text of your own array.
- **Adding and removing** give an `enum logger_status` and no 1 for every refusal. 0 is still the good
  answer, and has the name `LOGGER_OK`. So `if (status != 0)` goes on working, and `status == 1` fits
  only some refusals.
- **A control character from U+0080 to U+009F** is one space in a line, and no longer two.
- **One time for all streams.** In version 2, one file could have the time and another one not. A
  line in the short form still has none.
- **A stream can be there once.** Version 2 took the same file twice, with two destinations.
- **`logger_is_on()` and `is_cut_off` are a `bool`.** They were an `int` with 1 or 0. Compile the
  program and its libraries again: one that was compiled with the old headers reads them wrongly.

## From version 1 to version 2

The compiler finds each place, because every call has another name or another number of arguments:

| Version 1 | Version 2 |
|---|---|
| `logger_log(level, source, text, 0)` | `logger_log(level, source, text)` |
| `logger_log(level, source, text, length)` with what `snprintf()` returned | `logger_log_formatted(level, source, text, length)` |
| `logger_add()` | `logger_add_destination()` |
| `logger_remove()` | `logger_remove_destination()` |
| `{logger_write_to_stream, &stream, level}` | `logger_stream_destination(&stream, level)` |
| `logger_write_to_stream(message, &stream)` in a function of your own | once `target = logger_stream_destination(&stream, level)`, then `target.write_message(message, target.context)` |

What a call does is different in these cases:

- **A stream that can't be used,** such as one whose `fopen()` failed: `logger_add_destination()`
  refuses it. Version 1 took it, and lost every message.
- **A line that is cut** ends with a whole letter of UTF-8. In version 1 it could end in the middle
  of one.
- **The control characters from U+0080 to U+009F** become spaces too. Some terminals take them as a
  command.

One mistake is as easy as in version 1: a size in the place of the length, as in `sizeof(text)`. It
prints ` [cut off]` behind a whole text. Look at each call that you change.

If your tests have a destination of their own that keeps the messages, a `struct logger_recorder`
can take its place.
