# Upgrading liblogger

What a program has to change for each new major version of liblogger, with the newest first.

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
